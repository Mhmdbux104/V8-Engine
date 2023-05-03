// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <fstream>
#include <iostream>

#include "src/interpreter/bytecodes.h"

namespace v8 {
namespace internal {
namespace interpreter {

const int kIllegalBytecodeHandler = -1;
const int kIllegalBytecodeHandlerEncoding = 255;
// Any line in the profile beginning with this string represents a order of a
// builtin
const char* kBuiltinOrderMarker = "builtin_order";

void WriteBytecode(std::ofstream& out, Bytecode bytecode,
                   OperandScale operand_scale, int* count, int offset_table[],
                   int table_index) {
  DCHECK_NOT_NULL(count);
  if (Bytecodes::BytecodeHasHandler(bytecode, operand_scale)) {
    std::string name = Bytecodes::ToString(bytecode, operand_scale, "");

    // The handler for Star0 is used for all short star codes. Rename it to
    // something more generic.
    if (bytecode == Bytecode::kStar0) {
      DCHECK_EQ(operand_scale, OperandScale::kSingle);
      name = "ShortStar";
    }

    out << " \\\n  V(" << name << "Handler, interpreter::OperandScale::k"
        << operand_scale << ", interpreter::Bytecode::k"
        << Bytecodes::ToString(bytecode) << ")";
    offset_table[table_index] = *count;
    (*count)++;
  } else {
    offset_table[table_index] = kIllegalBytecodeHandler;
  }
}

void WriteHeader(const char* header_filename) {
  std::ofstream out(header_filename);

  out << "// Automatically generated from interpreter/bytecodes.h\n"
      << "// The following list macro is used to populate the builtins list\n"
      << "// with the bytecode handlers\n\n"
      << "#include <stdint.h>\n"
#ifdef BUILTIN_ORDER
      << "#include <stdlib.h>\n\n"
#else
      << "\n"
#endif
      << "#ifndef V8_BUILTINS_GENERATED_BYTECODES_BUILTINS_LIST\n"
      << "#define V8_BUILTINS_GENERATED_BYTECODES_BUILTINS_LIST\n\n"
      << "namespace v8 {\n"
      << "namespace internal {\n\n"
      << "#define BUILTIN_LIST_BYTECODE_HANDLERS(V)";

  constexpr int kTableSize =
      BytecodeOperands::kOperandScaleCount * Bytecodes::kBytecodeCount;
  int offset_table[kTableSize];
  int count = 0;
  int index = 0;

#define ADD_BYTECODES(Name, ...)                                             \
  WriteBytecode(out, Bytecode::k##Name, operand_scale, &count, offset_table, \
                index++);
  OperandScale operand_scale = OperandScale::kSingle;
  BYTECODE_LIST(ADD_BYTECODES)
  int single_count = count;
  operand_scale = OperandScale::kDouble;
  BYTECODE_LIST(ADD_BYTECODES)
  int wide_count = count - single_count;
  operand_scale = OperandScale::kQuadruple;
  BYTECODE_LIST(ADD_BYTECODES)
#undef ADD_BYTECODES
  int extra_wide_count = count - wide_count - single_count;
  CHECK_GT(single_count, wide_count);
  CHECK_EQ(single_count,
           Bytecodes::kBytecodeCount - Bytecodes::kShortStarCount + 1);
  CHECK_EQ(wide_count, extra_wide_count);
  out << "\n\nconstexpr int kNumberOfBytecodeHandlers = " << single_count
      << ";\n"
      << "constexpr int kNumberOfWideBytecodeHandlers = " << wide_count
      << ";\n\n"
      << "constexpr uint8_t kIllegalBytecodeHandlerEncoding = "
      << kIllegalBytecodeHandlerEncoding << ";\n\n"
      << "// Mapping from Bytecode to a dense form with all the illegal\n"
      << "// wide Bytecodes removed. Used to index into the builtins table.\n"
      << "constexpr uint8_t kWideBytecodeToBuiltinsMapping["
      << Bytecodes::kBytecodeCount << "] = {    \n";

  for (int i = Bytecodes::kBytecodeCount; i < 2 * Bytecodes::kBytecodeCount;
       ++i) {
    int offset = offset_table[i];
    if (offset == kIllegalBytecodeHandler) {
      offset = kIllegalBytecodeHandlerEncoding;
    } else {
      offset -= single_count;
    }
    out << offset << ", ";
  }

  out << "};\n\n";

#ifdef BUILTIN_ORDER
  const char* file_path = BUILTIN_ORDER;
  if (file_path) {
    out << "constexpr int32_t kIndexMap[] = {\n";
    std::ifstream order_input(file_path);
    for (std::string line; std::getline(order_input, line);) {
      std::string token;
      std::istringstream line_stream(line);
      if (!std::getline(line_stream, token, ',')) continue;
      if (token == kBuiltinOrderMarker) {
        // Any line starting with kBuiltinOrderMarker is a order of builtin.
        // The format is:
        //   literal kBuiltinOrderMarker , builtin_name , builtin_id
        std::string builtin_name;
        std::string builtin_id_str;
        CHECK(std::getline(line_stream, builtin_name, ','));
        CHECK(std::getline(line_stream, builtin_id_str, ','));
        out << "    " << builtin_id_str << ", // " << builtin_name << "\n";
      }
    }
    out << "};\n\n";

    out << "constexpr int32_t MapEmbeddedIndexToBuiltinIndex(int32_t "
           "embedded_index) {\n"
        << "  return kIndexMap[embedded_index];\n"
        << "}\n\n";

    out << "constexpr int MapBuiltinIndexToEmbeddedIndex(int32_t "
           "builtin_index) {\n"
        << "  switch (builtin_index) {\n";

    order_input.clear();
    order_input.seekg(0, std::ios::beg);

    int index = 0;
    for (std::string line; std::getline(order_input, line);) {
      std::string token;
      std::istringstream line_stream(line);
      if (!std::getline(line_stream, token, ',')) continue;
      if (token == kBuiltinOrderMarker) {
        // Any line starting with kBuiltinOrderMarker is a order of builtin.
        // The format is:
        //   literal kBuiltinOrderMarker , builtin_name , builtin_id
        std::string builtin_name;
        std::string builtin_id_str;
        CHECK(std::getline(line_stream, builtin_name, ','));
        CHECK(std::getline(line_stream, builtin_id_str, ','));
        out << "    case " << builtin_id_str << ": // " << builtin_name << "\n"
            << "      return " << index << ";\n";
        index++;
      }
    }
    out << "    case -1:\n"
        << "      return -1;\n"
        << "  }\n"
        << "  abort();\n"
        << "}\n\n";
  }

#endif  // BUILTIN_ORDER
  out << "}  // namespace internal\n"
      << "}  // namespace v8\n"
      << "#endif  // V8_BUILTINS_GENERATED_BYTECODES_BUILTINS_LIST\n";
}

}  // namespace interpreter
}  // namespace internal
}  // namespace v8

int main(int argc, const char* argv[]) {
  if (argc != 2) {
    std::cerr << "Usage: " << argv[0] << " <output filename>\n";
    std::exit(1);
  }

  v8::internal::interpreter::WriteHeader(argv[1]);

  return 0;
}
