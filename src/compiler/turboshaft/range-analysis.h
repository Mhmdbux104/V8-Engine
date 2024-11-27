// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_RANGE_ANALYSIS_H_
#define V8_COMPILER_TURBOSHAFT_RANGE_ANALYSIS_H_

#include <fstream>
#include <optional>

#include "src/compiler/turboshaft/abstract-analysis.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/typer.h"
#include "src/compiler/turboshaft/types.h"

namespace v8::internal {
class Zone;
}  // namespace v8::internal

namespace v8::internal::compiler::turboshaft {

class RangeAnalysis;
class Graph;

class RangeAnalysisResult {
 public:
  template <size_t Bits>
  class RangeT {
   public:
    using word_t = uint_type<Bits>;
    using type_t = WordType<Bits>;

    enum class Kind {
      kEmpty,
      kNumeric,
      kSymbolic,
      kUnknown,
    };

    RangeT() : kind_(Kind::kEmpty), type_(type_t::Any()) {}

    static RangeT Empty() { return RangeT{Kind::kEmpty}; }
    static RangeT Numeric(type_t type) { return RangeT{Kind::kNumeric, type}; }
    static RangeT Constant(word_t value) {
      return RangeT{Kind::kNumeric, type_t::Constant(value)};
    }
    // TODO(nicohartmann): Make naming Any/Unknown consistent.
    static RangeT Any() { return RangeT{Kind::kUnknown}; }

    bool IsAny() const { return kind_ == Kind::kUnknown; }
    bool IsNumeric() const { return kind_ == Kind::kNumeric; }
    type_t GetNumeric() const {
      DCHECK(IsNumeric());
      return type_;
    }
    std::optional<word_t> TryGetNumericConstant() const {
      if (!IsNumeric()) return std::nullopt;
      return GetNumeric().try_get_constant();
    }

    static bool LessThanOrEqual(const RangeT& lhs, const RangeT& rhs) {
      switch (lhs.kind_) {
        case Kind::kEmpty:
          return true;
        case Kind::kNumeric:
          switch (rhs.kind_) {
            case Kind::kEmpty:
              return false;
            case Kind::kNumeric:
              return lhs.type_.LessThanOrEqual(rhs.type_);
            case Kind::kSymbolic:
              UNIMPLEMENTED();
            case Kind::kUnknown:
              return true;
          }
          UNREACHABLE();
        case Kind::kSymbolic:
          UNIMPLEMENTED();
        case Kind::kUnknown:
          return rhs.kind_ == Kind::kUnknown;
      }
    }

    static RangeT LeastUpperBound(const RangeT& lhs, const RangeT& rhs,
                                  Zone* zone) {
      if (lhs.kind_ == Kind::kEmpty) return rhs;
      if (rhs.kind_ == Kind::kEmpty) return lhs;
      if (lhs.kind_ == Kind::kUnknown || rhs.kind_ == Kind::kUnknown)
        return Any();
      if (lhs.kind_ == Kind::kNumeric && rhs.kind_ == Kind::kNumeric) {
        type_t result = type_t::LeastUpperBound(lhs.type_, rhs.type_, zone);
        return RangeT{Kind::kNumeric, result};
      }
      UNIMPLEMENTED();
    }

    static RangeT Widen(const RangeT& old_range, const RangeT& new_range,
                        Zone* zone) {
      if (old_range.kind_ == Kind::kEmpty) return new_range;
      if (old_range.kind_ == Kind::kUnknown ||
          new_range.kind_ == Kind::kUnknown) {
        return RangeT::Any();
      }
      if (old_range.kind_ == Kind::kSymbolic) {
        UNIMPLEMENTED();
      }
      DCHECK_EQ(old_range.kind_, Kind::kNumeric);
      switch (new_range.kind_) {
        case Kind::kEmpty:
          UNREACHABLE();
        case Kind::kNumeric:
          return RangeT{Kind::kNumeric,
                        WordOperationTyper<Bits>::WidenMaximal(
                            old_range.type_, new_range.type_, zone)};
        case Kind::kSymbolic:
          UNIMPLEMENTED();
        case Kind::kUnknown:
          UNREACHABLE();
      }
      UNREACHABLE();
    }

    static RangeT Add(const RangeT& lhs, const RangeT& rhs, Zone* zone) {
      switch (lhs.kind_) {
        case Kind::kEmpty:
          return Empty();
        case Kind::kNumeric:
          switch (rhs.kind_) {
            case Kind::kEmpty:
              return Empty();
            case Kind::kNumeric:
              return RangeT{Kind::kNumeric, WordOperationTyper<Bits>::Add(
                                                lhs.type_, rhs.type_, zone)};
            case Kind::kSymbolic:
              UNIMPLEMENTED();
            case Kind::kUnknown:
              return Any();
          }
        case Kind::kSymbolic:
          UNIMPLEMENTED();
        case Kind::kUnknown:
          return Any();
      }
    }

    void Print(std::ostream& stream) const {
      switch (kind_) {
        case Kind::kUnknown:
          stream << "Unknown";
          break;
        case Kind::kNumeric:
          type_.PrintTo(stream);
          break;
        case Kind::kSymbolic:
          UNIMPLEMENTED();
        case Kind::kEmpty:
          stream << "[]";
          break;
      }
    }

    void Print() const {
      StdoutStream stream;
      Print(stream);
    }

    bool operator==(const RangeT& other) const {
      if (kind_ != other.kind_) return false;
      switch (kind_) {
        case Kind::kEmpty:
        case Kind::kUnknown:
          return true;
        case Kind::kSymbolic:
          UNIMPLEMENTED();
        case Kind::kNumeric:
          return type_ == other.type_;
      }
    }

   private:
    explicit RangeT(Kind kind, type_t type = type_t::Any())
        : kind_(kind), type_(type) {}
    Kind kind_;
    type_t type_;
  };

  using Range = RangeT<32>;

  using table_type = SnapshotTable<Range, OpIndex>;

  RangeAnalysisResult() = default;
  RangeAnalysisResult(RangeAnalysisResult&& other) V8_NOEXCEPT = default;
  RangeAnalysisResult& operator=(RangeAnalysisResult&& other)
      V8_NOEXCEPT = default;

  Range GetAt(OpIndex index, OpIndex at_instruction) const {
    auto& maybe_snapshot = input_snapshots_.value()[at_instruction];
    if (!maybe_snapshot.has_value()) return {};
    table_->MoveCurrentSnapshotTo(maybe_snapshot.value());
    auto key = opindex_to_key_map_.value()[index];
    if (!key.valid()) return {};
    return table_->Get(key);
  }

  void Print(std::ostream& stream,
             std::initializer_list<uint32_t> indices) const {
    for (OpIndex position : graph_->AllOperationIndices()) {
      stream << "[@" << position << "]: ";
      for (OpIndex index : graph_->AllOperationIndices()) {
        if (base::contains(indices, index.id())) {
          stream << "v" << index << ": ";
          GetAt(index, position).Print(stream);
          stream << ", ";
        }
      }
      stream << "\n";
    }
  }

  void PrintToHtml(const std::string& filename) const {
    std::initializer_list<uint32_t> highlight_ops = {71};
    const char* highlight_color = "lightgreen";

    std::ofstream file(filename);
    file << "<html><head><title>Range Analysis "
            "Results</title></head><body><table border=\"1\"><tr><td></td>";
    for (OpIndex index : graph_->AllOperationIndices()) {
      file << "<td>" << index << "</td>";
    }
    file << "</tr>";
    for (OpIndex index : graph_->AllOperationIndices()) {
      file << "<tr><td>" << index << "</td>";
      for (OpIndex incoming : graph_->AllOperationIndices()) {
        Range r = GetAt(incoming, index);
        if (base::contains(highlight_ops, incoming.id())) {
          file << "<td bgcolor=\"" << highlight_color << "\">";
        } else {
          file << "<td>";
        }
        if (!r.IsAny()) {
          r.Print(file);
        }
        file << "</td>";
      }
      file << "</tr>";
    }
    file << "</table></body></html>";
  }

 private:
  friend class RangeAnalysis;
  explicit RangeAnalysisResult(
      const Graph* graph, SnapshotTable<Range, OpIndex>* table,
      FixedOpIndexSidetable<typename table_type::MaybeSnapshot> input_snapshots,
      FixedOpIndexSidetable<typename table_type::Key> opindex_to_key_map)
      : graph_(graph),
        table_(table),
        input_snapshots_(std::move(input_snapshots)),
        opindex_to_key_map_(std::move(opindex_to_key_map)) {}
  RangeAnalysisResult(const RangeAnalysisResult&) = delete;
  RangeAnalysisResult& operator=(const RangeAnalysisResult&) = delete;

  const Graph* graph_ = nullptr;
  table_type* table_ = nullptr;
  std::optional<FixedOpIndexSidetable<typename table_type::MaybeSnapshot>>
      input_snapshots_;
  std::optional<FixedOpIndexSidetable<typename table_type::Key>>
      opindex_to_key_map_;
};

inline std::ostream& operator<<(std::ostream& stream,
                                const RangeAnalysisResult::Range& range) {
  range.Print(stream);
  return stream;
}

class RangeAnalysis
    : public AbstractAnalysis<RangeAnalysisResult::Range, RangeAnalysis> {
  using super = AbstractAnalysis<RangeAnalysisResult::Range, RangeAnalysis>;
  using Range = super::domain_type;

 public:
  static RangeAnalysisResult Run(const Graph& input_graph, Zone* zone);

  void ProcessOperation(OpIndex index, const Operation& op);
  void RefineBranch(OpIndex index, const BranchOp& op, bool direction);
  void RefineCondition(OpIndex index, const Operation& condition, bool result);
  bool LessThanOrEqual(const Range& lhs, const Range& rhs) const;
  Range Widen(const Range& old_range, const Range& new_range) const;

 private:
  RangeAnalysis(const Graph& input_graph, Zone* zone);
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_RANGE_ANALYSIS_H_
