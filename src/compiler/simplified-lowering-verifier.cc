// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/simplified-lowering-verifier.h"

#include "src/compiler/operation-typer.h"
#include "src/compiler/type-cache.h"

namespace v8 {
namespace internal {
namespace compiler {

void CheckOrSetType(Node* node, const Type& type) {
  DCHECK(!type.IsInvalid());

  if (NodeProperties::IsTyped(node)) {
    Type node_type = NodeProperties::GetType(node);
    if (!type.Is(node_type)) {
      std::ostringstream type_str;
      type.PrintTo(type_str);
      std::ostringstream node_type_str;
      node_type.PrintTo(node_type_str);

      FATAL(
          "SimplifiedLoweringVerifierError: verified type %s of node #%d:%s "
          "does not match with type %s assigned during lowering",
          type_str.str().c_str(), node->id(), node->op()->mnemonic(),
          node_type_str.str().c_str());
    }
  } else {
    NodeProperties::SetType(node, type);
  }
}

Truncation GeneralizeTruncation(const Truncation& truncation,
                                const Type& type) {
  IdentifyZeros identify_zeros = truncation.identify_zeros();
  switch (truncation.kind()) {
    case Truncation::TruncationKind::kAny: {
      if (!type.Maybe(Type::MinusZero())) {
        identify_zeros = IdentifyZeros::kDistinguishZeros;
      }
      return Truncation::Any(identify_zeros);
    }
    case Truncation::TruncationKind::kWord32: {
      if (type.Is(Type::Signed32OrMinusZero()) ||
          type.Is(Type::Unsigned32OrMinusZero())) {
        if (!type.Maybe(Type::MinusZero())) {
          identify_zeros = IdentifyZeros::kDistinguishZeros;
        }
        return Truncation::Any(identify_zeros);
      } else if (!type.Maybe(Type::MinusZero())) {
        return Truncation(Truncation::TruncationKind::kWord32,
                          kDistinguishZeros);
      }
      return truncation;
    }
    case Truncation::TruncationKind::kWord64: {
      if (type.Is(Type::BigInt())) {
        DCHECK_EQ(identify_zeros, IdentifyZeros::kDistinguishZeros);
        if (type.Is(Type::SignedBigInt64()) ||
            type.Is(Type::UnsignedBigInt64())) {
          return Truncation::Any(IdentifyZeros::kDistinguishZeros);
        }
        return truncation;
      } else if (type.Is(TypeCache::Get()->kSafeIntegerOrMinusZero)) {
        if (!type.Maybe(Type::MinusZero())) {
          identify_zeros = IdentifyZeros::kDistinguishZeros;
        }
        return Truncation::Any(identify_zeros);
      }
      return truncation;
    }

    default:
      UNREACHABLE();
  }
}

void SimplifiedLoweringVerifier::VisitNode(Node* node,
                                           OperationTyper& op_typer) {
  switch (node->opcode()) {
    case IrOpcode::kInt64Constant: {
      // Constants might be untyped, because they are cached in the graph and
      // used in different contexts such that no single type can be assigned.
      // Their type is provided by an introduced TypeGuard where necessary.
      break;
    }
    case IrOpcode::kCheckedFloat64ToInt32: {
      Type input_type = InputType(node, 0);
      DCHECK(input_type.Is(Type::Number()));

      IdentifyZeros identify_zeros = IdentifyZeros::kIdentifyZeros;
      const auto& p = CheckMinusZeroParametersOf(node->op());
      if (p.mode() == CheckForMinusZeroMode::kCheckForMinusZero) {
        // Remove -0 from input_type.
        input_type =
            Type::Intersect(input_type, Type::Signed32(), graph_zone());
        identify_zeros = IdentifyZeros::kDistinguishZeros;
      } else {
        input_type = Type::Intersect(input_type, Type::Signed32OrMinusZero(),
                                     graph_zone());
      }

      CheckOrSetType(node, input_type);
      SetTruncation(node, Truncation::Any(identify_zeros));
      break;
    }
    case IrOpcode::kInt32Add: {
      Type left_type = InputType(node, 0);
      Type right_type = InputType(node, 1);
      Type output_type = op_typer.NumberAdd(left_type, right_type);
      CheckOrSetType(node, output_type);

      Truncation left_trunc = InputTruncation(node, 0);
      Truncation right_trunc = InputTruncation(node, 1);
      CHECK(Truncation::Word32().IsLessGeneralThan(left_trunc));
      CHECK(Truncation::Word32().IsLessGeneralThan(right_trunc));

      IdentifyZeros identify_zeros =
          left_trunc.IdentifiesZeroAndMinusZero() ||
                  right_trunc.IdentifiesZeroAndMinusZero()
              ? IdentifyZeros::kIdentifyZeros
              : IdentifyZeros::kDistinguishZeros;
      Truncation output_trunc(Truncation::TruncationKind::kWord32,
                              identify_zeros);
      output_trunc = GeneralizeTruncation(output_trunc, output_type);
      SetTruncation(node, output_trunc);
      break;
    }
    case IrOpcode::kInt32Sub: {
      Type left_type = InputType(node, 0);
      Type right_type = InputType(node, 1);
      Type output_type = op_typer.NumberSubtract(left_type, right_type);
      CheckOrSetType(node, output_type);

      Truncation left_trunc = InputTruncation(node, 0);
      Truncation right_trunc = InputTruncation(node, 1);
      CHECK(Truncation::Word32().IsLessGeneralThan(left_trunc));
      CHECK(Truncation::Word32().IsLessGeneralThan(right_trunc));

      IdentifyZeros identify_zeros = left_trunc.identify_zeros();
      Truncation output_trunc(Truncation::TruncationKind::kWord32,
                              identify_zeros);
      output_trunc = GeneralizeTruncation(output_trunc, output_type);
      SetTruncation(node, output_trunc);
      break;
    }
    case IrOpcode::kChangeInt31ToTaggedSigned: {
      Type input_type = InputType(node, 0);
      CheckOrSetType(node, input_type);

      // ChangeInt31ToTaggedSigned is not truncating any values, so we can
      // simply forward input.
      Truncation input_trunc = InputTruncation(node, 0);
      Truncation output_trunc = GeneralizeTruncation(input_trunc, input_type);
      DCHECK_EQ(input_trunc, output_trunc);
      SetTruncation(node, output_trunc);
      break;
    }
    case IrOpcode::kChangeInt32ToTagged: {
      Type input_type = InputType(node, 0);
      CheckOrSetType(node, input_type);

      // ChangeInt32ToTagged is not truncating any values, so we can simply
      // forward input.
      Truncation input_trunc = InputTruncation(node, 0);
      Truncation output_trunc = GeneralizeTruncation(input_trunc, input_type);
      DCHECK_EQ(input_trunc, output_trunc);
      SetTruncation(node, output_trunc);
      break;
    }
    case IrOpcode::kInt64Add: {
      Type left_type = InputType(node, 0);
      Type right_type = InputType(node, 1);

      Type output_type;
      if (left_type.Is(Type::BigInt()) && right_type.Is(Type::BigInt())) {
        // BigInt x BigInt -> BigInt
        output_type = op_typer.BigIntAdd(left_type, right_type);
      } else if (left_type.Is(Type::Number()) &&
                 right_type.Is(Type::Number())) {
        // Number x Number -> Number
        output_type = op_typer.NumberAdd(left_type, right_type);
      } else {
        // Invalid type combination.
        std::ostringstream left_str, right_str;
        left_type.PrintTo(left_str);
        right_type.PrintTo(right_str);
        FATAL(
            "SimplifiedLoweringVerifierError: invalid combination of input "
            "types "
            "%s and %s for node #%d:%s",
            left_str.str().c_str(), right_str.str().c_str(), node->id(),
            node->op()->mnemonic());
      }
      CheckOrSetType(node, output_type);

      Truncation left_trunc = InputTruncation(node, 0);
      Truncation right_trunc = InputTruncation(node, 1);
      CHECK(Truncation::Word64().IsLessGeneralThan(left_trunc));
      CHECK(Truncation::Word64().IsLessGeneralThan(right_trunc));

      IdentifyZeros identify_zeros =
          left_trunc.IdentifiesZeroAndMinusZero() ||
                  right_trunc.IdentifiesZeroAndMinusZero()
              ? IdentifyZeros::kIdentifyZeros
              : IdentifyZeros::kDistinguishZeros;
      Truncation output_trunc(Truncation::TruncationKind::kWord64,
                              identify_zeros);
      output_trunc = GeneralizeTruncation(output_trunc, output_type);
      SetTruncation(node, output_trunc);
      break;
    }

    // TODO(nicohartmann): Review the below cases for truncation correctness.
    case IrOpcode::kChangeInt32ToInt64: {
      Type input_type = InputType(node, 0);
      CheckOrSetType(node, input_type);
      break;
    }
    case IrOpcode::kDeadValue: {
      CheckOrSetType(node, Type::None());
      break;
    }
    case IrOpcode::kTypeGuard: {
      Type input_type = Type::Any();
      if (is_recorded_type_guard(node)) {
        // In general, type guards might force unrelated types, so we just
        // use them as is and intersect with the input type only for those
        // inserted explicitly for the verification step.
        if (NodeProperties::IsTyped(node->InputAt(0))) {
          input_type = InputType(node, 0);
        }
      } else {
        input_type = InputType(node, 0);
      }
      Type output_type = op_typer.TypeTypeGuard(node->op(), input_type);
      CheckOrSetType(node, output_type);
      break;
    }
    case IrOpcode::kChangeTaggedSignedToInt64: {
      Type input_type = InputType(node, 0);
      if (input_type.Is(Type::Number())) {
        CheckOrSetType(node, input_type);
      } else if (input_type.Is(Type::BigInt())) {
        CheckOrSetType(node, input_type);
      } else {
        UNREACHABLE();
      }
      break;
    }
    case IrOpcode::kTruncateBigIntToWord64: {
      Type input_type = InputType(node, 0);
      CHECK(input_type.Is(Type::BigInt()));
      CheckOrSetType(node, input_type);
      break;
    }
    case IrOpcode::kCheckBigInt: {
      Type input_type = InputType(node, 0);
      input_type = Type::Intersect(input_type, Type::BigInt(), graph_zone());
      CheckOrSetType(node, input_type);
      break;
    }
    case IrOpcode::kReturn: {
      const int return_value_count = ValueInputCountOfReturn(node->op());
      for (int i = 0; i < return_value_count; ++i) {
        Type input_type = InputType(node, 1 + i);
        Truncation input_trunc = InputTruncation(node, 1 + i);
        switch (input_trunc.kind()) {
          case Truncation::TruncationKind::kWord32: {
            Type valid_type =
                Type::Union(Type::Signed32(), Type::Unsigned32(), graph_zone());
            CHECK(input_type.Is(valid_type));
            break;
          }
          default:
            // TODO(nicohartmann): Add remaining truncation kinds.
            break;
        }
      }
      break;
    }

    default:
      // TODO(nicohartmann): Support all operators.
      break;
  }
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
