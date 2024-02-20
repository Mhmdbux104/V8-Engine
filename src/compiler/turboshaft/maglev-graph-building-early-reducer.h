// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_MAGLEV_GRAPH_BUILDING_EARLY_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_MAGLEV_GRAPH_BUILDING_EARLY_REDUCER_H_

#include "src/compiler/feedback-source.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/deoptimizer/deoptimize-reason.h"
#include "src/maglev/maglev-ir.h"
#include "src/objects/cell.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

template <class Next>
class MaglevGraphBuildingEarlyReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(MaglevGraphBuildingEarlyReducer)

  V<Tagged> LoadPolymorphicTaggedField(
      V<Tagged> object, OpIndex frame_state, const FeedbackSource& feedback,
      const ZoneVector<maglev::PolymorphicAccessInfo>& access_infos) {
    return EmitPolymorphicAccesses(
        object, frame_state, feedback, access_infos,
        RegisterRepresentation::Tagged(),
        [this](V<Tagged> object,
               const maglev::PolymorphicAccessInfo& access_info) -> V<Tagged> {
          switch (access_info.kind()) {
            case maglev::PolymorphicAccessInfo::kNotFound:
              return __ HeapConstant(factory_->undefined_value());
            case maglev::PolymorphicAccessInfo::kConstant: {
              Handle<Object> constant = access_info.constant();
              if (IsSmi(*constant)) {
                return __ SmiConstant(Smi::cast(*constant));
              } else {
                DCHECK(IsHeapObject(*access_info.constant()));
                return __ HeapConstant(Handle<HeapObject>::cast(constant));
              }
            }
            case maglev::PolymorphicAccessInfo::kConstantDouble: {
              return __ ConvertFloat64ToHeapNumber(
                  __ Float64Constant(access_info.constant_double()));
            }
            case maglev::PolymorphicAccessInfo::kModuleExport: {
              V<Tagged> cell = __ HeapConstant(access_info.cell());
              return __ LoadTaggedField(cell, Cell::kValueOffset);
            }
            case maglev::PolymorphicAccessInfo::kDataLoad: {
              V<Tagged> result = LoadDataField(object, access_info);
              if (access_info.field_index().is_double()) {
                V<Float64> value =
                    __ LoadHeapNumberValue(V<HeapNumber>::Cast(result));
                return __ ConvertFloat64ToHeapNumber(value);
              }
              return result;
            }
            case maglev::PolymorphicAccessInfo::kStringLength:
              return __ TagSmi(__ StringLength(V<String>::Cast(object)));
          }
        });
  }

  V<Float64> LoadPolymorphicDoubleField(
      V<Tagged> object, OpIndex frame_state, const FeedbackSource& feedback,
      const ZoneVector<maglev::PolymorphicAccessInfo>& access_infos) {
    return EmitPolymorphicAccesses(
        object, frame_state, feedback, access_infos,
        RegisterRepresentation::Float64(),
        [this](V<Tagged> object,
               const maglev::PolymorphicAccessInfo& access_info) -> V<Float64> {
          switch (access_info.kind()) {
            case maglev::PolymorphicAccessInfo::kDataLoad: {
              V<Tagged> data = LoadDataField(object, access_info);
              switch (access_info.field_representation().kind()) {
                case Representation::kSmi:
                  return __ ChangeInt32ToFloat64(
                      __ UntagSmi(V<Smi>::Cast(data)));
                case Representation::kDouble:
                  return __ LoadHeapNumberValue(V<HeapNumber>::Cast(data));
                default:
                  UNREACHABLE();
              }
            }
            case maglev::PolymorphicAccessInfo::kConstant: {
              Handle<Object> constant = access_info.constant();
              if (IsSmi(*constant)) {
                return __ ChangeInt32ToFloat64(Smi::cast(*constant).value());
              } else {
                DCHECK(IsHeapNumber(*constant));
                return __ Float64Constant(
                    Handle<HeapNumber>::cast(constant)->value());
              }
            }
            case maglev::PolymorphicAccessInfo::kConstantDouble: {
              double constant = access_info.constant_double();
              return __ Float64Constant(constant);
            }
            case maglev::PolymorphicAccessInfo::kStringLength:
              return __ ChangeInt32ToFloat64(
                  __ StringLength(V<String>::Cast(object)));

            case maglev::PolymorphicAccessInfo::kModuleExport:
            case maglev::PolymorphicAccessInfo::kNotFound:
              UNREACHABLE();
          }
        });
  }

 private:
  template <typename Function>
  OpIndex EmitPolymorphicAccesses(
      V<Tagged> object, OpIndex frame_state, const FeedbackSource& feedback,
      const ZoneVector<maglev::PolymorphicAccessInfo>& access_infos,
      RegisterRepresentation result_rep, Function&& f) {
    Variable result = __ NewLoopInvariantVariable(result_rep);
    Label<> done(this);
    Label<> is_number(this);
    GOTO_IF(__ IsSmi(object), is_number);
    V<Map> map = __ LoadMapField(object);

    for (const maglev::PolymorphicAccessInfo& access_info : access_infos) {
      Label<> next(this);
      Label<> map_found(this);
      auto& maps = access_info.maps();

      bool has_number_map = false;
      if (compiler::HasOnlyStringMaps(base::VectorOf(maps))) {
        // TODO(dmercadier): HeapObjectIsString reloads the map of the object.
        // We should either make sure that this 2nd map load can always be
        // Load-eliminated, or introduce a MapIsString-like helper.
        GOTO_IF_NOT(__ HeapObjectIsString(object), next);
        GOTO(map_found);
      } else {
        for (auto it = maps.begin(); it != maps.end(); ++it) {
          if (IsHeapNumberMap(*it->object())) {
            if (it == maps.end() - 1) {
              GOTO_IF_NOT(__ TaggedEqual(map, __ HeapConstant(
                                                  factory_->heap_number_map())),
                          next);
              GOTO(map_found);
            } else {
              GOTO_IF(__ TaggedEqual(
                          map, __ HeapConstant(factory_->heap_number_map())),
                      map_found);
            }
            has_number_map = true;
          } else {
            if (it == maps.end() - 1) {
              __ GOTO_IF_NOT(__ TaggedEqual(map, __ HeapConstant(it->object())),
                             next);
              GOTO(map_found);
            } else {
              __ GOTO_IF(__ TaggedEqual(map, __ HeapConstant(it->object())),
                         map_found);
            }
          }
        }
      }

      if (has_number_map) {
        BIND(is_number);
      }
      BIND(map_found);
      __ SetVariable(result, f(object, access_info));
      GOTO(done);

      BIND(next);
    }

    if (!is_number.is_bound() && is_number.has_incoming_jump()) {
      GOTO(is_number);
      BIND(is_number);
    }
    __ Deoptimize(frame_state, DeoptimizeReason::kWrongMap, feedback);
    GOTO(done);

    BIND(done);
    return __ GetVariable(result);
  }

  V<Tagged> LoadDataField(V<Tagged> object,
                          const maglev::PolymorphicAccessInfo& access_info) {
    V<Tagged> load_source = object;
    if (access_info.holder().has_value()) {
      load_source = __ HeapConstant(access_info.holder().value().object());
    }
    FieldIndex field_index = access_info.field_index();
    if (!field_index.is_inobject()) {
      // The field is in the property array, first load it from there.
      load_source =
          __ LoadTaggedField(load_source, JSReceiver::kPropertiesOrHashOffset);
    }
    return __ LoadTaggedField(load_source, field_index.offset());
  }

  LocalIsolate* isolate_ = PipelineData::Get().isolate()->AsLocalIsolate();
  JSHeapBroker* broker_ = PipelineData::Get().broker();
  LocalFactory* factory_ = isolate_->factory();
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_MAGLEV_GRAPH_BUILDING_EARLY_REDUCER_H_
