// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_DEOPT_FRAME_VISITOR_H_
#define V8_MAGLEV_MAGLEV_DEOPT_FRAME_VISITOR_H_

#include <type_traits>

#include "src/maglev/maglev-interpreter-frame-state.h"
#include "src/maglev/maglev-ir.h"

namespace v8 {
namespace internal {
namespace maglev {

template <typename DeoptInfoT>
class DeoptInfoVisitor {
 public:
  template <typename Function>
  static void ForEager(DeoptInfoT* deopt_info, Function&& f) {
    DeoptInfoVisitor<DeoptInfoT> visitor(deopt_info);
    visitor.Visit(deopt_info->top_frame(), f);
  }

  template <typename Function>
  static void ForEagerWithInputLocations(DeoptInfoT* deopt_info, Function&& f) {
    DeoptInfoVisitor<DeoptInfoT> visitor(deopt_info);
    InputLocation* input_location = deopt_info->input_locations();
    visitor.Visit(deopt_info->top_frame(), f, input_location);
  }

  template <typename Function>
  static void ForLazy(DeoptInfoT* deopt_info, Function&& f) {
    DeoptInfoVisitor<DeoptInfoT> visitor(deopt_info);
    if (deopt_info->top_frame().parent()) {
      visitor.Visit(*deopt_info->top_frame().parent(), f);
    }
    const bool kSkipResultLocation = true;
    visitor.VisitSingleFrame<kSkipResultLocation>(deopt_info->top_frame(), f);
  }

  template <typename Function>
  static void ForLazyWithInputLocations(DeoptInfoT* deopt_info, Function&& f) {
    DeoptInfoVisitor<DeoptInfoT> visitor(deopt_info);
    InputLocation* input_location = deopt_info->input_locations();
    if (deopt_info->top_frame().parent()) {
      visitor.Visit(*deopt_info->top_frame().parent(), f, input_location);
    }
    const bool kSkipResultLocation = true;
    visitor.VisitSingleFrame<kSkipResultLocation>(deopt_info->top_frame(), f,
                                                  input_location);
  }

 private:
  const DeoptInfoT* deopt_info_;
  const VirtualObject::List virtual_objects_;

  using DeoptFrameT = std::conditional_t<std::is_const_v<DeoptInfoT>,
                                         const DeoptFrame, DeoptFrame>;

  explicit DeoptInfoVisitor(DeoptInfoT* deopt_info)
      : deopt_info_(deopt_info),
        virtual_objects_(GetVirtualObjects(deopt_info->top_frame())) {}

  template <typename Function, typename... Args>
  void Visit(DeoptFrameT& frame, Function&& f, Args&&... args) {
    if (frame.parent()) {
      Visit(*frame.parent(), f, std::forward<Args>(args)...);
    }
    VisitSingleFrame(frame, f, std::forward<Args>(args)...);
  }

  template <bool skip_frame_result = false, typename Function>
  void VisitSingleFrame(DeoptFrameT& frame, Function&& f) {
    auto updated_f = [&](ValueNode*& node) {
      DCHECK(!node->template Is<VirtualObject>());
      if (node->template Is<Identity>()) {
        node = node->input(0).node();
      }
      if (auto alloc = node->template TryCast<InlinedAllocation>()) {
        VirtualObject* vobject = virtual_objects_.FindAllocatedWith(alloc);
        if (vobject && alloc->HasBeenAnalysed() && alloc->HasBeenElided()) {
          return VisitVirtualObject(vobject, f);
        }
      }
      f(node);
    };
    VisitSingleFrameHelper<skip_frame_result>(frame, updated_f);
  }

  template <bool skip_frame_result = false, typename Function>
  void VisitSingleFrame(DeoptFrameT& frame, Function&& f,
                        InputLocation*& input_location) {
    auto updated_f = [&](auto node, InputLocation*& input_location) {
      DCHECK(!node->template Is<VirtualObject>());
      if (node->template Is<Identity>()) {
        node = node->input(0).node();
      }
      if (auto alloc = node->template TryCast<InlinedAllocation>()) {
        VirtualObject* vobject = virtual_objects_.FindAllocatedWith(alloc);
        if (vobject) {
          if (alloc->HasBeenAnalysed() && alloc->HasBeenElided()) {
            input_location++;  // Reserved for the inlined allocation.
            return VisitVirtualObject(vobject, f, input_location);
          } else {
            f(node, input_location);
            input_location +=
                vobject->InputLocationSizeNeeded(virtual_objects_) + 1;
          }
          return;
        }
        // If the allocation isn't in the virtual object list, it's the
        // return value from an (non-eager) inlined call. The value is escaping,
        // as we don't have enough information for object materialization during
        // deoptimization.
        // TODO(victorgomes): Support eliding VOs returned by a non-eager
        // inlined call.
        DCHECK_NULL(vobject);
        DCHECK(v8_flags.maglev_non_eager_inlining);
        DCHECK((alloc->HasBeenAnalysed() && alloc->HasEscaped()) ||
               alloc->IsEscaping());
        DCHECK(alloc->is_returned_value_from_inline_call());
      }
      f(node, input_location);
      input_location++;
    };
    VisitSingleFrameHelper<skip_frame_result>(frame, updated_f, input_location);
  }

  template <typename Function>
  void VisitVirtualObject(VirtualObject* vobject, Function&& f) {
    vobject->ForEachObjectField([&](ValueNode*& value) {
      if (value->Is<Identity>()) {
        value = value->input(0).node();
      }
      if (IsConstantNode(value->opcode())) {
        // No location assigned to constants.
        return;
      }
      // Special nodes.
      switch (value->opcode()) {
        case Opcode::kArgumentsElements:
        case Opcode::kArgumentsLength:
        case Opcode::kRestLength:
          // No location assigned to these opcodes.
          break;
        case Opcode::kVirtualObject:
          UNREACHABLE();
        case Opcode::kInlinedAllocation: {
          InlinedAllocation* alloc = value->Cast<InlinedAllocation>();
          VirtualObject* inner_vobject =
              virtual_objects_.FindAllocatedWith(alloc);
          CHECK_NOT_NULL(inner_vobject);
          // Check if it has escaped.
          if (alloc->HasBeenAnalysed() && alloc->HasBeenElided()) {
            VisitVirtualObject(inner_vobject, f);
          } else {
            f(value);
          }
          break;
        }
        default:
          f(value);
          break;
      }
    });
  }

  template <typename Function>
  void VisitVirtualObject(VirtualObject* vobject, Function&& f,
                          InputLocation*& input_location) {
    vobject->ForEachObjectField([&](ValueNode*& value) {
      if (value->Is<Identity>()) {
        value = value->input(0).node();
      }
      if (IsConstantNode(value->opcode())) {
        // No location assigned to constants.
        return;
      }
      // Special nodes.
      switch (value->opcode()) {
        case Opcode::kArgumentsElements:
        case Opcode::kArgumentsLength:
        case Opcode::kRestLength:
          // No location assigned to these opcodes.
          break;
        case Opcode::kVirtualObject:
          UNREACHABLE();
        case Opcode::kInlinedAllocation: {
          InlinedAllocation* alloc = value->Cast<InlinedAllocation>();
          VirtualObject* inner_vobject =
              virtual_objects_.FindAllocatedWith(alloc);
          CHECK_NOT_NULL(inner_vobject);
          // Check if it has escaped.
          if (alloc->HasBeenAnalysed() && alloc->HasBeenElided()) {
            input_location++;  // Reserved for the inlined allocation.
            VisitVirtualObject(inner_vobject, f, input_location);
          } else {
            f(value, input_location);
            input_location +=
                inner_vobject->InputLocationSizeNeeded(virtual_objects_) + 1;
          }
          break;
        }
        default:
          f(value, input_location);
          input_location++;
          break;
      }
    });
  }

  template <bool skip_result_location, typename Function, typename... Args>
  void VisitSingleFrameHelper(DeoptFrameT& frame, Function&& f,
                              Args&&... args) {
    switch (frame.type()) {
      case DeoptFrame::FrameType::kInterpretedFrame:
        f(frame.as_interpreted().closure(), std::forward<Args>(args)...);
        frame.as_interpreted().frame_state()->ForEachValue(
            frame.as_interpreted().unit(),
            [&](ValueNode*& node, interpreter::Register reg) {
              if constexpr (std::is_same_v<DeoptInfoT, LazyDeoptInfo>) {
                // Skip over the result location for lazy deopts, since it is
                // irrelevant for lazy deopts (unoptimized code will recreate
                // the result).
                if (skip_result_location && deopt_info_->IsResultRegister(reg))
                  return;
              }
              f(node, std::forward<Args>(args)...);
            });
        break;
      case DeoptFrame::FrameType::kInlinedArgumentsFrame: {
        // The inlined arguments frame can never be the top frame.
        f(frame.as_inlined_arguments().closure(), std::forward<Args>(args)...);
        for (ValueNode*& node : frame.as_inlined_arguments().arguments()) {
          f(node, std::forward<Args>(args)...);
        }
        break;
      }
      case DeoptFrame::FrameType::kConstructInvokeStubFrame: {
        f(frame.as_construct_stub().receiver(), std::forward<Args>(args)...);
        f(frame.as_construct_stub().context(), std::forward<Args>(args)...);
        break;
      }
      case DeoptFrame::FrameType::kBuiltinContinuationFrame:
        for (ValueNode*& node : frame.as_builtin_continuation().parameters()) {
          f(node, std::forward<Args>(args)...);
        }
        f(frame.as_builtin_continuation().context(),
          std::forward<Args>(args)...);
        break;
    }
  }
};

template <typename Function>
void EagerDeoptInfo::Visit(Function&& f) {
  DeoptInfoVisitor<EagerDeoptInfo>::ForEager(this, f);
}

template <typename Function>
void EagerDeoptInfo::VisitForEachInput(Function&& f) {
  DeoptInfoVisitor<EagerDeoptInfo>::ForEagerWithInputLocations(this, f);
}

template <typename Function>
void EagerDeoptInfo::VisitForEachInput(Function&& f) const {
  DeoptInfoVisitor<const EagerDeoptInfo>::ForEagerWithInputLocations(this, f);
}

template <typename Function>
void LazyDeoptInfo::Visit(Function&& f) {
  DeoptInfoVisitor<LazyDeoptInfo>::ForLazy(this, f);
}

template <typename Function>
void LazyDeoptInfo::VisitForEachInput(Function&& f) {
  DeoptInfoVisitor<LazyDeoptInfo>::ForLazyWithInputLocations(this, f);
}

template <typename Function>
void LazyDeoptInfo::VisitForEachInput(Function&& f) const {
  DeoptInfoVisitor<const LazyDeoptInfo>::ForLazyWithInputLocations(this, f);
}

}  // namespace maglev
}  // namespace internal
}  // namespace v8

#endif  // V8_MAGLEV_MAGLEV_DEOPT_FRAME_VISITOR_H_
