// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_PARSING_PREPARSED_SCOPE_DATA_H_
#define V8_PARSING_PREPARSED_SCOPE_DATA_H_

#include <set>
#include <unordered_map>
#include <vector>

#include "src/globals.h"
#include "src/handles.h"
#include "src/objects/shared-function-info.h"
#include "src/parsing/preparse-data.h"
// FIXME: deque
#include "src/zone/zone-chunk-list.h"

namespace v8 {
namespace internal {

template <typename T>
class Handle;

class PreParsedScopeDataOnHeap;

/*

  Skipping inner functions.

  Consider the following code:
  (function eager_outer() {
    function lazy_inner() {
      let a;
      function skip_me() { a; }
    }

    return lazy_inner;
  })();

  ... lazy_inner(); ...

  When parsing the code the first time, eager_outer is parsed and lazy_inner
  (and everything inside it) is preparsed. When lazy_inner is called, we don't
  want to parse or preparse skip_me again. Instead, we want to skip over it,
  since it has already been preparsed once.

  In order to be able to do this, we need to store the information needed for
  allocating the variables in lazy_inner when we preparse it, and then later do
  scope allocation based on that data.

  We need the following data for each scope in lazy_inner's scope tree:
  For each Variable:
  - is_used
  - maybe_assigned
  - has_forced_context_allocation

  For each Scope:
  - inner_scope_calls_eval_.

  ProducedPreParsedScopeData implements storing the above mentioned data and
  ConsumedPreParsedScopeData implements restoring it.

 */

// Remove from ParseInfo
// Remove from Script

class PreParser;
class PreParsedScopeDataOnHeap;

class ProducedPreParsedScopeData : public ZoneObject {
 public:
  explicit ProducedPreParsedScopeData(Zone* zone)
      : backing_store_(zone), data_for_inner_functions_(zone), scope_data_start_(-1) {}

  explicit ProducedPreParsedScopeData(Handle<PreParsedScopeDataOnHeap> data, Zone* zone)
      : backing_store_(zone), data_for_inner_functions_(zone), scope_data_start_(-1),
        previously_produced_preparsed_scope_data_(data) {}
       // FIXME: can I set the size?

  class DataGatheringScope {
   public:
    DataGatheringScope(DeclarationScope* function_scope, PreParser* preparser);
    ~DataGatheringScope();

    void MarkFunctionAsSkippable(int end_position, int num_inner_functions);

   private:
    DeclarationScope* function_scope_;
    PreParser* preparser_;
    ProducedPreParsedScopeData* parent_data_;
  };

  // Saves the information needed for allocating the Scope's (and its
  // subscopes') variables.
  void SaveScopeAllocationData(DeclarationScope* scope);

  // Cannot be const because of
  // https://bugs.chromium.org/p/v8/issues/detail?id=6473
  Handle<PreParsedScopeDataOnHeap> Serialize(Isolate* isolate);

  static bool ScopeNeedsData(Scope* scope);
  static bool ScopeIsSkippableFunctionScope(Scope* scope);

 private:
  void AddSkippableFunction(int start_position, int end_position, int num_parameters, int num_inner_functions, LanguageMode language_mode, bool uses_super_property);

  void SaveDataForScope(Scope* scope);
  void SaveDataForVariable(Variable* var);
  void SaveDataForInnerScopes(Scope* scope);

  // TODO(marja): Make the backing store more efficient once we know exactly
  // what data is needed.
  ZoneChunkList<uint32_t> backing_store_;
  ZoneChunkList<ProducedPreParsedScopeData*> data_for_inner_functions_;
  int scope_data_start_;

  // ProducedPreParsedScopeData can also mask a Handle<PreParsedScopeDataOnHeap>
  // which was produced already earlier. This happens for deeper lazy functions.
  Handle<PreParsedScopeDataOnHeap> previously_produced_preparsed_scope_data_;

  DISALLOW_COPY_AND_ASSIGN(ProducedPreParsedScopeData);
};


class ConsumedPreParsedScopeData {
 public:
  ConsumedPreParsedScopeData() : index_(1), child_index_(0) {}
  ~ConsumedPreParsedScopeData() {}

  void SetData(Handle<PreParsedScopeDataOnHeap> data);

  bool HasData() const {
    return !data_.is_null();
  }

  void GetDataForSkippableFunction(int start_position, int* end_position, int* num_parameters, int* num_inner_functions, bool* uses_super_property, LanguageMode* language_mode, ProducedPreParsedScopeData** produced_preparsed_scope_data, Zone* zone);

  // Restores the information needed for allocating the Scope's (and its
  // subscopes') variables.
  void RestoreScopeAllocationData(DeclarationScope* scope);

  // Skips the data about skippable functions, moves straight to the scope
  // allocation data. Useful for tests which don't want to verify only the scope
  // allocation data.
  void SkipFunctionDataForTesting();

 private:
  void RestoreData(Scope* scope, PodArray<uint32_t>* scope_data, bool root_scope);
  void RestoreDataForVariable(Variable* var, PodArray<uint32_t>* scope_data);
  void RestoreDataForInnerScopes(Scope* scope, PodArray<uint32_t>* scope_data);

  Handle<PreParsedScopeDataOnHeap> data_;
  int index_;
  int child_index_;

  DISALLOW_COPY_AND_ASSIGN(ConsumedPreParsedScopeData);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_PARSING_PREPARSED_SCOPE_DATA_H_
