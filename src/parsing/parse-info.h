// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_PARSING_PARSE_INFO_H_
#define V8_PARSING_PARSE_INFO_H_

#include <map>
#include <memory>
#include <vector>

#include "include/v8.h"
#include "src/base/export-template.h"
#include "src/common/globals.h"
#include "src/handles/handles.h"
#include "src/objects/function-kind.h"
#include "src/objects/function-syntax-kind.h"
#include "src/objects/script.h"
#include "src/parsing/pending-compilation-error-handler.h"
#include "src/parsing/preparse-data.h"

namespace v8 {

class Extension;

namespace internal {

class AccountingAllocator;
class AstRawString;
class AstStringConstants;
class AstValueFactory;
class CompilerDispatcher;
class DeclarationScope;
class FunctionLiteral;
class RuntimeCallStats;
class Logger;
class SourceRangeMap;
class Utf16CharacterStream;
class Zone;

// Macro defining the flags passed to an parse + unoptimized compile task.
//
// Slightly funky syntax as this macro is used for defining both bitfields and
// accessor methods.
//
// Format:
//   V(Name, type, bit-size, getter, setter, __VA_ARGS__)
#define UNOPTIMIZED_COMPILE_FLAG_LIST(V, ...)                                  \
  V(Toplevel, bool, 1, is_toplevel, set_toplevel, __VA_ARGS__)                 \
  V(Eager, bool, 1, is_eager, set_eager, __VA_ARGS__)                          \
  V(Eval, bool, 1, is_eval, set_eval, __VA_ARGS__)                             \
  V(OuterLanguageMode, LanguageMode, 1, outer_language_mode,                   \
    set_outer_language_mode, __VA_ARGS__)                                      \
  V(ParseRestriction, ParseRestriction, 1, parse_restriction,                  \
    set_parse_restriction, __VA_ARGS__)                                        \
  V(Module, bool, 1, is_module, set_module, __VA_ARGS__)                       \
  V(AllowLazyParsing, bool, 1, allow_lazy_parsing, set_allow_lazy_parsing,     \
    __VA_ARGS__)                                                               \
  V(LazyCompile, bool, 1, lazy_compile, set_lazy_compile, __VA_ARGS__)         \
  V(CollectTypeProfile, bool, 1, collect_type_profile,                         \
    set_collect_type_profile, __VA_ARGS__)                                     \
  V(CoverageEnabled, bool, 1, coverage_enabled, set_coverage_enabled,          \
    __VA_ARGS__)                                                               \
  V(BlockCoverageEnabled, bool, 1, block_coverage_enabled,                     \
    set_block_coverage_enabled, __VA_ARGS__)                                   \
  V(IsAsmWasmBroken, bool, 1, is_asm_wasm_broken, set_asm_wasm_broken,         \
    __VA_ARGS__)                                                               \
  V(ClassScopeHasPrivateBrand, bool, 1, class_scope_has_private_brand,         \
    set_class_scope_has_private_brand, __VA_ARGS__)                            \
  V(kRequiresInstanceMembersInitializer, bool, 1,                              \
    requires_instance_members_initializer,                                     \
    set_requires_instance_members_initializer, __VA_ARGS__)                    \
  V(kHasStaticPrivateMethodsOrAccessors, bool, 1,                              \
    has_static_private_methods_or_accessors,                                   \
    set_has_static_private_methods_or_accessors, __VA_ARGS__)                  \
  V(MightAlwaysOpt, bool, 1, might_always_opt, set_might_always_opt,           \
    __VA_ARGS__)                                                               \
  V(AllowNativesSyntax, bool, 1, allow_natives_syntax,                         \
    set_allow_natives_syntax, __VA_ARGS__)                                     \
  V(AllowLazyCompile, bool, 1, allow_lazy_compile, set_allow_lazy_compile,     \
    __VA_ARGS__)                                                               \
  V(AllowHarmonyDynamicImport, bool, 1, allow_harmony_dynamic_import,          \
    set_allow_harmony_dynamic_import, __VA_ARGS__)                             \
  V(AllowHarmonyImportMeta, bool, 1, allow_harmony_import_meta,                \
    set_allow_harmony_import_meta, __VA_ARGS__)                                \
  V(AllowHarmonyOptionalChaining, bool, 1, allow_harmony_optional_chaining,    \
    set_allow_harmony_optional_chaining, __VA_ARGS__)                          \
  V(AllowHarmonyPrivateMethods, bool, 1, allow_harmony_private_methods,        \
    set_allow_harmony_private_methods, __VA_ARGS__)                            \
  V(IsOneshotIIFE, bool, 1, is_oneshot_iife, set_is_oneshot_iife, __VA_ARGS__) \
  V(CollectSourcePositions, bool, 1, collect_source_positions,                 \
    set_collect_source_positions, __VA_ARGS__)                                 \
  V(AllowHarmonyNullish, bool, 1, allow_harmony_nullish,                       \
    set_allow_harmony_nullish, __VA_ARGS__)                                    \
  V(AllowHarmonyToplevelAwait, bool, 1, allow_harmony_top_level_await,         \
    set_allow_harmony_top_level_await, __VA_ARGS__)                            \
  V(REPLMode, bool, 1, is_repl_mode, set_repl_mode, __VA_ARGS__)               \
  V(FunctionKind, FunctionKind, 5, function_kind, set_function_kind,           \
    __VA_ARGS__)                                                               \
  V(FunctionSyntaxKind, FunctionSyntaxKind, 3, function_syntax_kind,           \
    set_function_syntax_kind, __VA_ARGS__)

// Macro defining the flags returned by a parse operation.
//
// Format (as above):
//   V(Name, type, bit-size, getter, setter, __VA_ARGS__)
#define PARSE_OUTPUT_FLAG_LIST(V, ...)                                        \
  V(AllowEvalCache, bool, 1, allow_eval_cache, set_allow_eval_cache,          \
    __VA_ARGS__)                                                              \
  V(ContainsAsmModule, bool, 1, contains_asm_module, set_contains_asm_module, \
    __VA_ARGS__)                                                              \
  V(LanguageMode, LanguageMode, 1, language_mode, set_language_mode,          \
    __VA_ARGS__)

// The flags for a parse + unoptimized compile operation.
class V8_EXPORT_PRIVATE UnoptimizedCompileFlags {
 public:
  UnoptimizedCompileFlags(Isolate* isolate, SharedFunctionInfo shared);
  UnoptimizedCompileFlags(Isolate* isolate, Script script);

  static UnoptimizedCompileFlags ForToplevelCompile(Isolate* isolate,
                                                    bool is_user_javascript,
                                                    LanguageMode language_mode,
                                                    REPLMode repl_mode);

  // Set function info flags based on those in either FunctionLiteral or
  // SharedFunctionInfo |function|
  template <typename T>
  void SetFlagsFromFunction(T function);

// Accessor methods for flags.
#define DEFINE_FLAG_ACCESSORS(flag, type, bits, getter, setter, _) \
  type getter() const { return flag##Field::decode(flags_); }      \
  void setter(type val) { flags_ = flag##Field::update(flags_, val); }

  UNOPTIMIZED_COMPILE_FLAG_LIST(DEFINE_FLAG_ACCESSORS)
#undef DEFINE_FLAG_ACCESSORS

  int script_id() const { return script_id_; }

 private:
  UnoptimizedCompileFlags(Isolate* isolate, int script_id);

  void SetFlagsForToplevelCompile(bool is_collecting_type_profile,
                                  bool is_user_javascript,
                                  LanguageMode language_mode,
                                  REPLMode repl_mode);
  void SetFlagsForFunctionFromScript(Script script);

#define DEFINE_BIT_FIELDS_FLAG_LIST_ADAPTER_EXPANDED(flag, type, bits, getter, \
                                                     setter, V, _)             \
  V(flag##Field, type, bits, _)
  // MSVC __VA_ARGS__ expansion hack.
#define DEFINE_BIT_FIELDS_FLAG_LIST_ADAPTER(...) \
  EXPAND(DEFINE_BIT_FIELDS_FLAG_LIST_ADAPTER_EXPANDED(__VA_ARGS__))
#define DEFINE_BIT_FIELDS_FLAG_LIST(V, _) \
  UNOPTIMIZED_COMPILE_FLAG_LIST(DEFINE_BIT_FIELDS_FLAG_LIST_ADAPTER, V, _)

  DEFINE_BIT_FIELDS_64(DEFINE_BIT_FIELDS_FLAG_LIST)

#undef DEFINE_BIT_FIELDS_FLAG_LIST
#undef DEFINE_BIT_FIELDS_FLAG_LIST_ADAPTER
#undef DEFINE_BIT_FIELDS_FLAG_LIST_ADAPTER_EXPANDED

  uint64_t flags_;
  int script_id_;
};

// A container for the inputs, configuration options, and outputs of parsing.
class V8_EXPORT_PRIVATE ParseInfo {
 public:
  explicit ParseInfo(Isolate*, UnoptimizedCompileFlags flags);
  ParseInfo(Isolate* isolate, Script script);
  ParseInfo(Isolate* isolate, Script script, UnoptimizedCompileFlags flags);
  ParseInfo(Isolate* isolate, SharedFunctionInfo shared);
  ParseInfo(Isolate* isolate, SharedFunctionInfo shared,
            UnoptimizedCompileFlags flags);

  // Creates a new parse info based on parent top-level |outer_parse_info| for
  // function |literal|.
  static std::unique_ptr<ParseInfo> FromParent(
      const ParseInfo* outer_parse_info, AccountingAllocator* zone_allocator,
      const FunctionLiteral* literal, const AstRawString* function_name);

  ~ParseInfo();

  template <typename LocalIsolate>
  EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
  Handle<Script> CreateScript(LocalIsolate* isolate, Handle<String> source,
                              ScriptOriginOptions origin_options,
                              NativesFlag natives = NOT_NATIVES_CODE);

  // Either returns the ast-value-factory associcated with this ParseInfo, or
  // creates and returns a new factory if none exists.
  AstValueFactory* GetOrCreateAstValueFactory();

  Zone* zone() const { return zone_.get(); }

// Getters for flags.
#define DEFINE_FLAG_GETTER(flag, type, bits, getter, setter, _) \
  type getter() const { return flags_.getter(); }

  UNOPTIMIZED_COMPILE_FLAG_LIST(DEFINE_FLAG_GETTER)
#undef DEFINE_FLAG_GETTER

// Accessor methods for output flags.
#define DEFINE_FLAG_ACCESSORS(flag, type, bits, getter, setter, _)   \
  type getter() const { return flag##Field::decode(output_flags_); } \
  void setter(type val) {                                            \
    output_flags_ = flag##Field::update(output_flags_, val);         \
  }

  PARSE_OUTPUT_FLAG_LIST(DEFINE_FLAG_ACCESSORS)
#undef DEFINE_FLAG_ACCESSORS

  Utf16CharacterStream* character_stream() const {
    return character_stream_.get();
  }
  void set_character_stream(
      std::unique_ptr<Utf16CharacterStream> character_stream);
  void ResetCharacterStream();

  v8::Extension* extension() const { return extension_; }
  void set_extension(v8::Extension* extension) { extension_ = extension; }

  void set_consumed_preparse_data(std::unique_ptr<ConsumedPreparseData> data) {
    consumed_preparse_data_.swap(data);
  }
  ConsumedPreparseData* consumed_preparse_data() {
    return consumed_preparse_data_.get();
  }

  DeclarationScope* script_scope() const { return script_scope_; }
  void set_script_scope(DeclarationScope* script_scope) {
    script_scope_ = script_scope;
  }

  AstValueFactory* ast_value_factory() const {
    DCHECK(ast_value_factory_.get());
    return ast_value_factory_.get();
  }

  const AstRawString* function_name() const { return function_name_; }
  void set_function_name(const AstRawString* function_name) {
    function_name_ = function_name;
  }

  FunctionLiteral* literal() const { return literal_; }
  void set_literal(FunctionLiteral* literal) { literal_ = literal; }

  DeclarationScope* scope() const;

  uintptr_t stack_limit() const { return stack_limit_; }
  void set_stack_limit(uintptr_t stack_limit) { stack_limit_ = stack_limit; }

  uint64_t hash_seed() const { return hash_seed_; }
  void set_hash_seed(uint64_t hash_seed) { hash_seed_ = hash_seed; }

  int start_position() const { return start_position_; }
  void set_start_position(int start_position) {
    start_position_ = start_position;
  }

  int end_position() const { return end_position_; }
  void set_end_position(int end_position) { end_position_ = end_position; }

  int parameters_end_pos() const { return parameters_end_pos_; }
  void set_parameters_end_pos(int parameters_end_pos) {
    parameters_end_pos_ = parameters_end_pos;
  }

  int function_literal_id() const { return function_literal_id_; }
  void set_function_literal_id(int function_literal_id) {
    function_literal_id_ = function_literal_id;
  }

  bool is_wrapped_as_function() const {
    return function_syntax_kind() == FunctionSyntaxKind::kWrapped;
  }

  int max_function_literal_id() const { return max_function_literal_id_; }
  void set_max_function_literal_id(int max_function_literal_id) {
    max_function_literal_id_ = max_function_literal_id;
  }

  const AstStringConstants* ast_string_constants() const {
    return ast_string_constants_;
  }
  void set_ast_string_constants(
      const AstStringConstants* ast_string_constants) {
    ast_string_constants_ = ast_string_constants;
  }

  RuntimeCallStats* runtime_call_stats() const { return runtime_call_stats_; }
  void set_runtime_call_stats(RuntimeCallStats* runtime_call_stats) {
    runtime_call_stats_ = runtime_call_stats;
  }
  Logger* logger() const { return logger_; }
  void set_logger(Logger* logger) { logger_ = logger; }

  void AllocateSourceRangeMap();
  SourceRangeMap* source_range_map() const { return source_range_map_; }
  void set_source_range_map(SourceRangeMap* source_range_map) {
    source_range_map_ = source_range_map;
  }

  PendingCompilationErrorHandler* pending_error_handler() {
    return &pending_error_handler_;
  }

  class ParallelTasks {
   public:
    explicit ParallelTasks(CompilerDispatcher* compiler_dispatcher)
        : dispatcher_(compiler_dispatcher) {
      DCHECK(dispatcher_);
    }

    void Enqueue(ParseInfo* outer_parse_info, const AstRawString* function_name,
                 FunctionLiteral* literal);

    using EnqueuedJobsIterator =
        std::forward_list<std::pair<FunctionLiteral*, uintptr_t>>::iterator;

    EnqueuedJobsIterator begin() { return enqueued_jobs_.begin(); }
    EnqueuedJobsIterator end() { return enqueued_jobs_.end(); }

    CompilerDispatcher* dispatcher() { return dispatcher_; }

   private:
    CompilerDispatcher* dispatcher_;
    std::forward_list<std::pair<FunctionLiteral*, uintptr_t>> enqueued_jobs_;
  };

  ParallelTasks* parallel_tasks() { return parallel_tasks_.get(); }

  void CheckFlagsForFunctionFromScript(Script script);

  //--------------------------------------------------------------------------
  // TODO(titzer): these should not be part of ParseInfo.
  //--------------------------------------------------------------------------
  Handle<FixedArray> wrapped_arguments() const { return wrapped_arguments_; }
  void set_wrapped_arguments(Handle<FixedArray> wrapped_arguments) {
    wrapped_arguments_ = wrapped_arguments;
  }

  MaybeHandle<ScopeInfo> maybe_outer_scope_info() const {
    return maybe_outer_scope_info_;
  }
  void set_outer_scope_info(Handle<ScopeInfo> outer_scope_info) {
    maybe_outer_scope_info_ = outer_scope_info;
  }

  int script_id() const { return flags_.script_id(); }
  //--------------------------------------------------------------------------

 private:
  ParseInfo(AccountingAllocator* zone_allocator, UnoptimizedCompileFlags flags);

  void CheckFlagsForToplevelCompileFromScript(Script script,
                                              bool is_collecting_type_profile);

#define DEFINE_BIT_FIELDS_FLAG_LIST_ADAPTER_EXPANDED(flag, type, bits, getter, \
                                                     setter, V, _)             \
  V(flag##Field, type, bits, _)
  // MSVC __VA_ARGS__ expansion hack.
#define DEFINE_BIT_FIELDS_FLAG_LIST_ADAPTER(...) \
  EXPAND(DEFINE_BIT_FIELDS_FLAG_LIST_ADAPTER_EXPANDED(__VA_ARGS__))
#define DEFINE_BIT_FIELDS_FLAG_LIST(V, _) \
  PARSE_OUTPUT_FLAG_LIST(DEFINE_BIT_FIELDS_FLAG_LIST_ADAPTER, V, _)

  DEFINE_BIT_FIELDS(DEFINE_BIT_FIELDS_FLAG_LIST)

#undef DEFINE_BIT_FIELDS_FLAG_LIST
#undef DEFINE_BIT_FIELDS_FLAG_LIST_ADAPTER
#undef DEFINE_BIT_FIELDS_FLAG_LIST_ADAPTER_EXPANDED

  //------------- Inputs to parsing and scope analysis -----------------------
  UnoptimizedCompileFlags flags_;
  std::unique_ptr<Zone> zone_;
  v8::Extension* extension_;
  DeclarationScope* script_scope_;
  uintptr_t stack_limit_;
  uint64_t hash_seed_;
  int start_position_;
  int end_position_;
  int parameters_end_pos_;
  int function_literal_id_;
  int max_function_literal_id_;

  // TODO(titzer): Move handles out of ParseInfo.
  Handle<FixedArray> wrapped_arguments_;
  MaybeHandle<ScopeInfo> maybe_outer_scope_info_;

  //----------- Inputs+Outputs of parsing and scope analysis -----------------
  std::unique_ptr<Utf16CharacterStream> character_stream_;
  std::unique_ptr<ConsumedPreparseData> consumed_preparse_data_;
  std::unique_ptr<AstValueFactory> ast_value_factory_;
  const class AstStringConstants* ast_string_constants_;
  const AstRawString* function_name_;
  RuntimeCallStats* runtime_call_stats_;
  Logger* logger_;
  SourceRangeMap* source_range_map_;  // Used when block coverage is enabled.
  std::unique_ptr<ParallelTasks> parallel_tasks_;

  //----------- Output of parsing and scope analysis ------------------------
  FunctionLiteral* literal_;
  PendingCompilationErrorHandler pending_error_handler_;
  uint32_t output_flags_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_PARSING_PARSE_INFO_H_
