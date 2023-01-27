// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/snapshot/static-roots-gen.h"

#include <fstream>
#include <initializer_list>
#include <ranges>

#include "src/common/globals.h"
#include "src/common/ptr-compr-inl.h"
#include "src/execution/isolate.h"
#include "src/objects/instance-type-inl.h"
#include "src/objects/instance-type.h"
#include "src/objects/visitors.h"
#include "src/roots/roots-inl.h"
#include "src/roots/roots.h"
#include "src/roots/static-roots.h"

namespace v8 {
namespace internal {

constexpr RootIndex kSkipSentinel = RootIndex::kRootListLength;

// Define some object type ranges of interest
//
// These are manually curated lists of objects that are explicitly placed next
// to each other on the read only heap and also correspond to important instance
// type ranges.

constexpr std::initializer_list<RootIndex> kStringTypes = {
#define ELEMENT(type, size, name, CamelName) RootIndex::k##CamelName##Map,
    STRING_TYPE_LIST(ELEMENT)
#undef ELEMENT
};
constexpr std::initializer_list<RootIndex> kInternalizedStringTypes = {
#define ELEMENT(type, size, name, CamelName)        \
  (InstanceTypeChecker::IsInternalizedString(type)) \
      ? RootIndex::k##CamelName##Map                \
      : kSkipSentinel,
    STRING_TYPE_LIST(ELEMENT)
#undef ELEMENT
};
constexpr std::initializer_list<RootIndex> kStringAndSymbolTypes = {
#define ELEMENT(type, size, name, CamelName) RootIndex::k##CamelName##Map,
    STRING_TYPE_LIST(ELEMENT)
#undef ELEMENT
        RootIndex::kSymbolMap,
};
constexpr std::initializer_list<RootIndex> kFreeSpaceOrFillerTypes = {
    RootIndex::kFreeSpaceMap, RootIndex::kOnePointerFillerMap,
    RootIndex::kTwoPointerFillerMap};

constexpr std::initializer_list<RootIndex> kFunctionTemplateInfoTypes = {
    RootIndex::kFunctionTemplateInfoMap, RootIndex::kObjectTemplateInfoMap};

#define ROOT_PTR_RANGES(V)                           \
  V(FreeSpaceOrFillerMap, kFreeSpaceOrFillerTypes)   \
  V(StringMap, kStringTypes)                         \
  V(InternalizedStringMap, kInternalizedStringTypes) \
  V(NameMap, kStringAndSymbolTypes)                  \
  V(TemplateInfoMap, kFunctionTemplateInfoTypes)

class StaticRootsTableGenImpl {
 public:
  explicit StaticRootsTableGenImpl(Isolate* isolate) {
#define ADD_RANGE(name, types) root_ranges_.emplace_back(#name, types);
    ROOT_PTR_RANGES(ADD_RANGE)
#undef ADD_RANGE

    const auto ro_roots = ReadOnlyRoots(isolate);
    // Collect all roots
    {
      RootIndex pos = RootIndex::kFirstReadOnlyRoot;
#define ADD_ROOT(_, value, CamelName)                       \
  {                                                         \
    Tagged_t ptr = V8HeapCompressionScheme::CompressTagged( \
        ro_roots.unchecked_##value().ptr());                \
    sorted_roots_[ptr].push_back({pos, #CamelName});        \
    ++pos;                                                  \
  }
      READ_ONLY_ROOT_LIST(ADD_ROOT)
#undef ADD_ROOT
    }

    // Compute start and end of ranges
    for (auto& entry : sorted_roots_) {
      Tagged_t ptr = entry.first;
      auto& roots = entry.second;

      for (auto& root : roots) {
        RootIndex pos = root.first;
        std::string& name = root.second;
        for (auto& range : root_ranges_) {
          range.apply(name, pos, ptr);
        }
      }
    }
  }

  // Used to compute ranges of objects next to each other on the r/o heap
  class ObjectRange {
   public:
    ObjectRange(const char* name, const std::list<RootIndex> objects)
        : name_(name), objects_(objects) {}
    ~ObjectRange() {
      CHECK(!open_);
      CHECK(!start_.empty());
      CHECK(!end_.empty());
    }

    ObjectRange(ObjectRange& range) = delete;
    ObjectRange& operator=(ObjectRange& range) = delete;
    ObjectRange(ObjectRange&& range) V8_NOEXCEPT = default;
    ObjectRange& operator=(ObjectRange&& range) V8_NOEXCEPT = default;

    void apply(const std::string& root, RootIndex idx, Tagged_t ptr) {
      if (idx == kSkipSentinel) return;
      auto test = [&](RootIndex obj) {
        return std::find(objects_.begin(), objects_.end(), obj) !=
               objects_.end();
      };
      if (open_) {
        if (test(idx)) {
          end_ = root;
        } else {
          open_ = false;
        }
        return;
      }

      if (start_.empty()) {
        if (test(idx)) {
          start_ = root;
          open_ = true;
        }
      } else {
        CHECK_WITH_MSG(!test(idx), (name_ +
                                    " does not specify a continuous range of "
                                    "objects. There is a gap before " +
                                    root)
                                       .c_str());
      }
    }

    const std::string& name() const { return name_; }
    const std::string& start() const { return start_; }
    const std::string& end() const { return end_; }

   private:
    std::string name_;
    std::string start_;
    std::string end_;

    std::list<RootIndex> objects_;
    bool open_ = false;
  };

  const std::map<Tagged_t, std::list<std::pair<RootIndex, std::string>>>&
  sorted_roots() {
    return sorted_roots_;
  }

  const std::list<ObjectRange>& root_ranges() { return root_ranges_; }

  const ObjectRange& get_range(const std::string& name) {
    for (auto& range : root_ranges_) {
      if (range.name() == name) {
        return range;
      }
    }
    UNREACHABLE();
  }

 private:
  std::map<Tagged_t, std::list<std::pair<RootIndex, std::string>>>
      sorted_roots_;
  std::list<ObjectRange> root_ranges_;
};

// Check if the computed ranges are still valid, ie. all their members lie
// between known boundaries.
void StaticRootsTableGen::VerifyRanges(Isolate* isolate) {
#if V8_STATIC_ROOTS_BOOL
  ReadOnlyRoots ro_roots(isolate);
#define CHECK_RANGE(name, types)                                               \
  for (auto type : types) {                                                    \
    if (type == kSkipSentinel) continue;                                       \
    Tagged_t ptr = V8HeapCompressionScheme::CompressTagged(ro_roots.at(type)); \
    CHECK_GE(ptr, StaticReadOnlyRoot::kFirst##name);                           \
    CHECK_LE(ptr, StaticReadOnlyRoot::kLast##name);                            \
  }
  ROOT_PTR_RANGES(CHECK_RANGE)
#undef CHECK_RANGE
#endif  // V8_STATIC_ROOTS_BOOL
}

void StaticRootsTableGen::write(Isolate* isolate, const char* file) {
  CHECK_WITH_MSG(!V8_STATIC_ROOTS_BOOL,
                 "Re-generating the table of roots is only supported in builds "
                 "with v8_enable_static_roots disabled");
  CHECK(file);
  static_assert(static_cast<int>(RootIndex::kFirstReadOnlyRoot) == 0);

  std::ofstream out(file);

  out << "// Copyright 2022 the V8 project authors. All rights reserved.\n"
      << "// Use of this source code is governed by a BSD-style license "
         "that can be\n"
      << "// found in the LICENSE file.\n"
      << "\n"
      << "// This file is automatically generated by "
         "`tools/dev/gen-static-roots.py`. Do\n// not edit manually.\n"
      << "\n"
      << "#ifndef V8_ROOTS_STATIC_ROOTS_H_\n"
      << "#define V8_ROOTS_STATIC_ROOTS_H_\n"
      << "\n"
      << "#include \"src/common/globals.h\"\n"
      << "\n"
      << "#if V8_STATIC_ROOTS_BOOL\n"
      << "\n"
      << "// Disabling Wasm or Intl invalidates the contents of "
         "static-roots.h.\n"
      << "// TODO(olivf): To support static roots for multiple build "
         "configurations we\n"
      << "//              will need to generate target specific versions of "
         "this file.\n"
      << "static_assert(V8_ENABLE_WEBASSEMBLY);\n"
      << "static_assert(V8_INTL_SUPPORT);\n"
      << "\n"
      << "namespace v8 {\n"
      << "namespace internal {\n"
      << "\n"
      << "struct StaticReadOnlyRoot {\n";

  // Output a symbol for every root. Ordered by ptr to make it easier to see the
  // memory layout of the read only page.
  const auto size = static_cast<int>(RootIndex::kReadOnlyRootsCount);
  StaticRootsTableGenImpl gen(isolate);

  for (auto& entry : gen.sorted_roots()) {
    Tagged_t ptr = entry.first;
    auto& roots = entry.second;

    for (auto& root : roots) {
      const std::string& name = root.second;
      out << "  static constexpr Tagged_t k" << name << " =";
      if (name.length() + 39 > 80) out << "\n     ";
      out << " " << reinterpret_cast<void*>(ptr) << ";\n";
    }
  }
  out << "\n";

  // Output interesting ranges of consecutive roots
  for (const auto& rng : gen.root_ranges()) {
    out << "  static constexpr Tagged_t kFirst" << rng.name() << " =";
    if (rng.name().length() + rng.start().length() + 39 > 80) out << "\n     ";
    out << " k" << rng.start() << ";\n";
    out << "  static constexpr Tagged_t kLast" << rng.name() << " =";
    if (rng.name().length() + rng.end().length() + 38 > 80) out << "\n     ";
    out << " k" << rng.end() << ";\n";
  }
  out << "};\n";

  // Output in order of roots table
  out << "\nstatic constexpr std::array<Tagged_t, " << size
      << "> StaticReadOnlyRootsPointerTable = {\n";

  {
#define ENTRY(_1, _2, CamelName) \
  { out << "    StaticReadOnlyRoot::k" << #CamelName << ",\n"; }
    READ_ONLY_ROOT_LIST(ENTRY)
#undef ENTRY
    out << "};\n";
  }

  out << "\n}  // namespace internal\n"
      << "}  // namespace v8\n"
      << "#endif  // V8_STATIC_ROOTS_BOOL\n"
      << "#endif  // V8_ROOTS_STATIC_ROOTS_H_\n";
}

}  // namespace internal
}  // namespace v8
