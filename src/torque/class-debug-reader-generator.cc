// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/flags/flags.h"
#include "src/torque/implementation-visitor.h"
#include "src/torque/type-oracle.h"

namespace v8 {
namespace internal {
namespace torque {

constexpr char kTqObjectOverrideDecls[] =
    R"(  std::vector<std::unique_ptr<ObjectProperty>> GetProperties(
      d::MemoryAccessor accessor) const override;
  const char* GetName() const override;
  void Visit(TqObjectVisitor* visitor) const override;
  bool IsSuperclassOf(const TqObject* other) const override;
)";

constexpr char kObjectClassListDefinition[] = R"(
const d::ClassList kObjectClassList {
  sizeof(kObjectClassNames) / sizeof(const char*),
  kObjectClassNames,
};
)";

namespace {
enum TypeStorage {
  kAsStoredInHeap,
  kUncompressed,
};

// A convenient way to keep track of several different ways that we might need
// to represent a field's type in the generated C++.
class DebugFieldType {
 public:
  explicit DebugFieldType(const Field& field) : field_(field) {}

  bool IsTagged() const {
    return field_.name_and_type.type->IsSubtypeOf(TypeOracle::GetTaggedType());
  }

  // Get the type that should be used for this field's value within code that is
  // compiled as part of the debug helper library. In particular, this
  // simplifies any tagged type to a plain uintptr_t because the debug helper
  // compiles without most of the V8 runtime code.
  std::string GetValueType(TypeStorage storage) const {
    if (IsTagged()) {
      return storage == kAsStoredInHeap ? "i::Tagged_t" : "uintptr_t";
    }
    // Note that we need constexpr names to resolve correctly in the global
    // namespace, because we're passing them as strings to a debugging
    // extension. We can verify this during build of the debug helper, because
    // we use this type for a local variable below, and generate this code in
    // a disjoint namespace. However, we can't emit a useful error at this
    // point. Instead we'll emit a comment that might be helpful.
    return GetOriginalType(storage) +
           " /*Failing? Ensure constexpr type name is fully qualified and "
           "necessary #includes are in debug-helper-internal.h*/";
  }

  // Get the type that should be used to represent a field's type to debugging
  // tools that have full V8 symbols. The types returned from this method are
  // fully qualified and may refer to object types that are not included in the
  // compilation of the debug helper library.
  std::string GetOriginalType(TypeStorage storage) const {
    if (field_.name_and_type.type->IsStructType()) {
      // There's no meaningful type we could use here, because the V8 symbols
      // don't have any definition of a C++ struct matching this struct type.
      return "";
    }
    if (IsTagged()) {
      if (storage == kAsStoredInHeap && COMPRESS_POINTERS_BOOL) {
        return "v8::internal::TaggedValue";
      }
      base::Optional<const ClassType*> field_class_type =
          field_.name_and_type.type->ClassSupertype();
      return "v8::internal::" +
             (field_class_type.has_value()
                  ? (*field_class_type)->GetGeneratedTNodeTypeName()
                  : "Object");
    }
    const Type* constexpr_version =
        field_.name_and_type.type->ConstexprVersion();
    if (constexpr_version == nullptr) {
      Error("Type '", field_.name_and_type.type->ToString(),
            "' requires a constexpr representation")
          .Position(field_.pos);
      return "";
    }
    return constexpr_version->GetGeneratedTypeName();
  }

 private:
  const Field& field_;
};

void GenerateClassDebugReader(const ClassType& type, std::ostream& h_contents,
                              std::ostream& cc_contents, std::ostream& visitor,
                              std::ostream& class_names,
                              std::unordered_set<const ClassType*>* done) {
  // Make sure each class only gets generated once.
  if (!done->insert(&type).second) return;
  const ClassType* super_type = type.GetSuperClass();

  // We must emit the classes in dependency order. If the super class hasn't
  // been emitted yet, go handle it first.
  if (super_type != nullptr) {
    GenerateClassDebugReader(*super_type, h_contents, cc_contents, visitor,
                             class_names, done);
  }

  // Classes with undefined layout don't grant any particular value here and may
  // not correspond with actual C++ classes, so skip them.
  if (type.HasUndefinedLayout()) return;

  const std::string name = type.name();
  const std::string super_name =
      super_type == nullptr ? "Object" : super_type->name();
  h_contents << "\nclass Tq" << name << " : public Tq" << super_name << " {\n";
  h_contents << " public:\n";
  h_contents << "  inline Tq" << name << "(uintptr_t address) : Tq"
             << super_name << "(address) {}\n";
  h_contents << kTqObjectOverrideDecls;

  cc_contents << "\nconst char* Tq" << name << "::GetName() const {\n";
  cc_contents << "  return \"v8::internal::" << name << "\";\n";
  cc_contents << "}\n";

  cc_contents << "\nvoid Tq" << name
              << "::Visit(TqObjectVisitor* visitor) const {\n";
  cc_contents << "  visitor->Visit" << name << "(this);\n";
  cc_contents << "}\n";

  cc_contents << "\nbool Tq" << name
              << "::IsSuperclassOf(const TqObject* other) const {\n";
  cc_contents
      << "  return GetName() != other->GetName() && dynamic_cast<const Tq"
      << name << "*>(other) != nullptr;\n";
  cc_contents << "}\n";

  visitor << "  virtual void Visit" << name << "(const Tq" << name
          << "* object) {\n";
  visitor << "    Visit" << super_name << "(object);\n";
  visitor << "  }\n";

  class_names << "  \"v8::internal::" << name << "\",\n";

  std::stringstream get_props_impl;

  for (const Field& field : type.fields()) {
    const Type* field_type = field.name_and_type.type;
    if (field_type == TypeOracle::GetVoidType()) continue;
    const std::string& field_name = field.name_and_type.name;
    bool is_field_tagged = field_type->IsSubtypeOf(TypeOracle::GetTaggedType());
    const StructType* field_struct_type = StructType::DynamicCast(field_type);
    size_t field_size = 0;

    // If the current field is a struct, create a vector describing its fields
    // and calculate its total size.
    std::string struct_field_list =
        "std::vector<std::unique_ptr<StructProperty>>()";
    if (field_struct_type) {
      struct_field_list = field_name + "_struct_field_list";
      get_props_impl << "  std::vector<std::unique_ptr<StructProperty>> "
                     << struct_field_list << ";\n";
      size_t struct_offset = 0;
      for (const Field& struct_field : field_struct_type->fields()) {
        DebugFieldType struct_field_type(struct_field);
        size_t struct_field_size = 0;
        std::tie(struct_field_size, std::ignore) =
            struct_field.GetFieldSizeInformation();
        if (struct_field_size !=
            static_cast<size_t>(TargetArchitecture::TaggedSize())) {
          // If we ever actually need different sizes of struct fields, then we
          // can define the packing and alignment rules. Until then, let's keep
          // it simple.
          Error(
              "Structs with fields of non-tagged size cannot (yet) be used as "
              "class members")
              .Position(struct_field.pos);
        }
        get_props_impl << "  " << struct_field_list
                       << ".push_back(std::make_unique<StructProperty>(\""
                       << struct_field.name_and_type.name << "\", \""
                       << struct_field_type.GetOriginalType(kAsStoredInHeap)
                       << "\", \""
                       << struct_field_type.GetOriginalType(kUncompressed)
                       << "\", " << struct_offset << "));\n";
        struct_offset += struct_field_size;
      }
      struct_field_list = "std::move(" + struct_field_list + ")";
      field_size = struct_offset;
    } else {
      std::tie(field_size, std::ignore) = field.GetFieldSizeInformation();
    }

    const std::string field_getter =
        "Get" + CamelifyString(field_name) + "Value";
    const std::string address_getter =
        "Get" + CamelifyString(field_name) + "Address";

    std::string count_value = "1";
    std::string property_kind = "d::PropertyKind::kSingle";
    std::string index_param;
    std::string index_offset;
    if (field.index) {
      const Type* index_type = field.index->type;
      std::string index_type_name;
      if (index_type == TypeOracle::GetSmiType()) {
        index_type_name = "uintptr_t";
        count_value =
            "i::PlatformSmiTagging::SmiToInt(indexed_field_count.value)";
      } else if (!index_type->IsSubtypeOf(TypeOracle::GetTaggedType())) {
        const Type* constexpr_index = index_type->ConstexprVersion();
        if (constexpr_index == nullptr) {
          Error("Type '", index_type->ToString(),
                "' requires a constexpr representation");
          continue;
        }
        index_type_name = constexpr_index->GetGeneratedTypeName();
        count_value = "indexed_field_count.value";
      } else {
        Error("Unsupported index type: ", index_type);
        continue;
      }
      get_props_impl << "  Value<" << index_type_name
                     << "> indexed_field_count = Get"
                     << CamelifyString(field.index->name)
                     << "Value(accessor);\n";
      property_kind = "GetArrayKind(indexed_field_count.validity)";
      index_param = ", size_t offset";
      index_offset = " + offset * sizeof(value)";
    }

    DebugFieldType debug_field_type(field);
    get_props_impl << "  result.push_back(std::make_unique<ObjectProperty>(\""
                   << field_name << "\", \""
                   << debug_field_type.GetOriginalType(kAsStoredInHeap)
                   << "\", \""
                   << debug_field_type.GetOriginalType(kUncompressed) << "\", "
                   << address_getter << "(), " << count_value << ", "
                   << field_size << ", " << struct_field_list << ", "
                   << property_kind << "));\n";

    // Emit a function to get the address of the field.
    h_contents << "  uintptr_t " << address_getter << "() const;\n";
    cc_contents << "\nuintptr_t Tq" << name << "::" << address_getter
                << "() const {\n";
    cc_contents << "  return address_ - i::kHeapObjectTag + " << field.offset
                << ";\n";
    cc_contents << "}\n";

    // Emit a function get the value of the field, or the value from an indexed
    // position within an array field. Currently not implemented for struct
    // fields.
    if (!field_type->IsStructType()) {
      std::string field_value_type =
          debug_field_type.GetValueType(kUncompressed);
      h_contents << "  Value<" << field_value_type << "> " << field_getter
                 << "(d::MemoryAccessor accessor " << index_param
                 << ") const;\n";
      cc_contents << "\nValue<" << field_value_type << "> Tq" << name
                  << "::" << field_getter << "(d::MemoryAccessor accessor"
                  << index_param << ") const {\n";
      cc_contents << "  " << debug_field_type.GetValueType(kAsStoredInHeap)
                  << " value{};\n";
      cc_contents << "  d::MemoryAccessResult validity = accessor("
                  << address_getter << "()" << index_offset
                  << ", reinterpret_cast<uint8_t*>(&value), sizeof(value));\n";
      cc_contents << "  return {validity, "
                  << (is_field_tagged ? "EnsureDecompressed(value, address_)"
                                      : "value")
                  << "};\n";
      cc_contents << "}\n";
    }
  }

  h_contents << "};\n";

  cc_contents << "\nstd::vector<std::unique_ptr<ObjectProperty>> Tq" << name
              << "::GetProperties(d::MemoryAccessor accessor) const {\n";
  cc_contents << "  std::vector<std::unique_ptr<ObjectProperty>> result = Tq"
              << super_name << "::GetProperties(accessor);\n";
  cc_contents << get_props_impl.str();
  cc_contents << "  return result;\n";
  cc_contents << "}\n";
}
}  // namespace

void ImplementationVisitor::GenerateClassDebugReaders(
    const std::string& output_directory) {
  const std::string file_name = "class-debug-readers-tq";
  std::stringstream h_contents;
  std::stringstream cc_contents;
  h_contents << "// Provides the ability to read object properties in\n";
  h_contents << "// postmortem or remote scenarios, where the debuggee's\n";
  h_contents << "// memory is not part of the current process's address\n";
  h_contents << "// space and must be read using a callback function.\n\n";
  {
    IncludeGuardScope include_guard(h_contents, file_name + ".h");

    h_contents << "#include <cstdint>\n";
    h_contents << "#include <vector>\n";
    h_contents
        << "\n#include \"tools/debug_helper/debug-helper-internal.h\"\n\n";

    h_contents << "// Unset a windgi.h macro that causes conflicts.\n";
    h_contents << "#ifdef GetBValue\n";
    h_contents << "#undef GetBValue\n";
    h_contents << "#endif\n\n";

    cc_contents << "#include \"torque-generated/" << file_name << ".h\"\n";
    cc_contents << "#include \"include/v8-internal.h\"\n\n";
    cc_contents << "namespace i = v8::internal;\n\n";

    NamespaceScope h_namespaces(h_contents, {"v8_debug_helper_internal"});
    NamespaceScope cc_namespaces(cc_contents, {"v8_debug_helper_internal"});

    std::stringstream visitor;
    visitor << "\nclass TqObjectVisitor {\n";
    visitor << " public:\n";
    visitor << "  virtual void VisitObject(const TqObject* object) {}\n";

    std::stringstream class_names;

    std::unordered_set<const ClassType*> done;
    for (const TypeAlias* alias : GlobalContext::GetClasses()) {
      const ClassType* type = ClassType::DynamicCast(alias->type());
      GenerateClassDebugReader(*type, h_contents, cc_contents, visitor,
                               class_names, &done);
    }

    visitor << "};\n";
    h_contents << visitor.str();

    cc_contents << "\nconst char* kObjectClassNames[] {\n";
    cc_contents << class_names.str();
    cc_contents << "};\n";
    cc_contents << kObjectClassListDefinition;
  }
  WriteFile(output_directory + "/" + file_name + ".h", h_contents.str());
  WriteFile(output_directory + "/" + file_name + ".cc", cc_contents.str());
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
