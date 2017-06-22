// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

class ValidationVisitor {
  Zone* zone_;
  ZoneVector<ValueType> locals_;

  struct Control {
    size_t arity = 0;
    ValueType* types = nullptr;

    Control() {}

    Control(Zone* zone, const BlockTypeOperand<true>& operand)
        : arity(operand.arity),
          types(zone->NewArray<ValueType>(operand.arity)) {
      for (unsigned i = 0; i < arity; ++i) {
        types[i] = operand.read_entry(i);
      }
    }
  };

  struct Value {
    ValueType type;
    const byte* pc = nullptr;

    Value() : type(kWasmStmt) {}
    explicit Value(ValueType type) : type(type) {}
  };

  bool CheckType(Value val, ValueType expected) {
    if (val.type != expected && val.type != kWasmVar && expected != kWasmVar) {
      const byte* pc = decoder->pc();
      decoder->error(pc, "Type error");
      return false;
    }
    return true;
  }

 public:
  using Value = struct Value;
  using Control = struct Control;

  explicit ValidationVisitor(Zone* zone) : zone_(zone), locals_(zone) {}

  // For error reporting.
  // TODO(eholk): factor out the error reporting.
  WasmDecoder* decoder = nullptr;

  void CreateParam(size_t index, ValueType type) { CreateLocal(index, type); }

  void CreateLocal(size_t index, ValueType type) {
    DCHECK_EQ(locals_.size(), index);
    locals_.emplace_back(type);
  }

  Value ExprI32Const(int32_t i) { return Value(kWasmI32); }

  Value ExprGetLocal(uint32_t index) {
    if (index < locals_.size()) {
      return Value(locals_[index]);
    } else {
      decoder->error(decoder->pc(), "invalid local index");

      return Value();
    }
  }

  void ExprNop() {}

  void ExprBr(const BreakDepthOperand<true>& operand) {
    // TODO(eholk): validate this.
    // decoder->Validate(decoder->pc(), operand, control);
  }

  Control PushBlock() { return Control(); }
  Control PushBlock(const BlockTypeOperand<true>& operand) {
    return Control(zone_, operand);
  }
  Control PushIf(Value cond, const BlockTypeOperand<true>& operand) {
    if (CheckType(cond, kWasmI32)) {
      return Control(zone_, operand);
    }

    return Control();
  }
  void PopBlock(Control& block) {
    // TODO(eholk): check the type of the stack
  }
};
