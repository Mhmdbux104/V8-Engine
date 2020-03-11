// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/parsing/parse-info.h"

#include "src/ast/ast-source-ranges.h"
#include "src/ast/ast-value-factory.h"
#include "src/ast/ast.h"
#include "src/common/globals.h"
#include "src/compiler-dispatcher/compiler-dispatcher.h"
#include "src/heap/heap-inl.h"
#include "src/logging/counters.h"
#include "src/logging/log.h"
#include "src/numbers/hash-seed-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/scope-info.h"
#include "src/zone/zone.h"

namespace v8 {
namespace internal {

UnoptimizedCompileFlags::UnoptimizedCompileFlags(Isolate* isolate,
                                                 int script_id)
    : flags_(
          CollectSourcePositionsField::encode(
              !FLAG_enable_lazy_source_positions ||
              isolate->NeedsDetailedOptimizedCodeLineInfo()) |
          CoverageEnabledField::encode(
              !isolate->is_best_effort_code_coverage()) |
          BlockCoverageEnabledField::encode(isolate->is_block_code_coverage()) |
          CollectTypeProfileField::encode(
              isolate->is_collecting_type_profile()) |
          MightAlwaysOptField::encode(FLAG_always_opt ||
                                      FLAG_prepare_always_opt) |
          AllowLazyCompileField::encode(FLAG_lazy) |
          AllowNativesSyntaxField::encode(FLAG_allow_natives_syntax) |
          AllowHarmonyDynamicImportField::encode(FLAG_harmony_dynamic_import) |
          AllowHarmonyImportMetaField::encode(FLAG_harmony_import_meta) |
          AllowHarmonyOptionalChainingField::encode(
              FLAG_harmony_optional_chaining) |
          AllowHarmonyNullishField::encode(FLAG_harmony_nullish) |
          AllowHarmonyPrivateMethodsField::encode(
              FLAG_harmony_private_methods) |
          AllowHarmonyToplevelAwaitField::encode(FLAG_harmony_top_level_await) |
          FunctionKindField::encode(FunctionKind::kNormalFunction) |
          FunctionSyntaxKindField::encode(FunctionSyntaxKind::kDeclaration)),
      script_id_(script_id) {}

UnoptimizedCompileFlags::UnoptimizedCompileFlags(Isolate* isolate,
                                                 SharedFunctionInfo shared)
    : UnoptimizedCompileFlags(isolate, Script::cast(shared.script()).id()) {
  SetFlagsFromFunction(&shared);

  set_allow_lazy_parsing(true);
  set_asm_wasm_broken(shared.is_asm_wasm_broken());
  set_repl_mode(shared.is_repl_mode());

  Script script = Script::cast(shared.script());
  SetFlagsForFunctionFromScript(script);

  // CollectTypeProfile uses its own feedback slots. If we have existing
  // FeedbackMetadata, we can only collect type profile if the feedback vector
  // has the appropriate slots.
  set_collect_type_profile(
      isolate->is_collecting_type_profile() &&
      (shared.HasFeedbackMetadata()
           ? shared.feedback_metadata().HasTypeProfileSlot()
           : script.IsUserJavaScript()));
}

UnoptimizedCompileFlags::UnoptimizedCompileFlags(Isolate* isolate,
                                                 Script script)
    : UnoptimizedCompileFlags(isolate, script.id()) {
  SetFlagsForFunctionFromScript(script);
  SetFlagsForToplevelCompile(isolate->is_collecting_type_profile(),
                             script.IsUserJavaScript(), outer_language_mode(),
                             construct_repl_mode(script.is_repl_mode()));
  if (script.is_wrapped()) {
    set_function_syntax_kind(FunctionSyntaxKind::kWrapped);
  }
}

// static
UnoptimizedCompileFlags UnoptimizedCompileFlags::ForToplevelCompile(
    Isolate* isolate, bool is_user_javascript, LanguageMode language_mode,
    REPLMode repl_mode) {
  UnoptimizedCompileFlags flags(isolate, isolate->GetNextScriptId());
  flags.SetFlagsForToplevelCompile(isolate->is_collecting_type_profile(),
                                   is_user_javascript, language_mode,
                                   repl_mode);

  LOG(isolate,
      ScriptEvent(Logger::ScriptEventType::kReserveId, flags.script_id()));
  return flags;
}

template <typename T>
void UnoptimizedCompileFlags::SetFlagsFromFunction(T function) {
  set_outer_language_mode(function->language_mode());
  set_function_kind(function->kind());
  set_function_syntax_kind(function->syntax_kind());
  set_requires_instance_members_initializer(
      function->requires_instance_members_initializer());
  set_class_scope_has_private_brand(function->class_scope_has_private_brand());
  set_has_static_private_methods_or_accessors(
      function->has_static_private_methods_or_accessors());
  set_toplevel(function->is_toplevel());
  set_is_oneshot_iife(function->is_oneshot_iife());
}

void UnoptimizedCompileFlags::SetFlagsForToplevelCompile(
    bool is_collecting_type_profile, bool is_user_javascript,
    LanguageMode language_mode, REPLMode repl_mode) {
  set_allow_lazy_parsing(true);
  set_toplevel(true);
  set_collect_type_profile(is_user_javascript && is_collecting_type_profile);
  set_outer_language_mode(
      stricter_language_mode(this->outer_language_mode(), language_mode));
  set_repl_mode(repl_mode == REPLMode::kYes);

  set_block_coverage_enabled(is_user_javascript && block_coverage_enabled());
}

void UnoptimizedCompileFlags::SetFlagsForFunctionFromScript(Script script) {
  DCHECK_EQ(script_id_, script.id());

  set_eval(script.compilation_type() == Script::COMPILATION_TYPE_EVAL);
  set_module(script.origin_options().IsModule());
  DCHECK(!(is_eval() && is_module()));

  set_block_coverage_enabled(script.IsUserJavaScript() &&
                             block_coverage_enabled());
}

ParseInfo::ParseInfo(AccountingAllocator* zone_allocator,
                     UnoptimizedCompileFlags flags)
    : flags_(flags),
      zone_(std::make_unique<Zone>(zone_allocator, ZONE_NAME)),
      extension_(nullptr),
      script_scope_(nullptr),
      stack_limit_(0),
      hash_seed_(0),
      start_position_(0),
      end_position_(0),
      parameters_end_pos_(kNoSourcePosition),
      function_literal_id_(kFunctionLiteralIdInvalid),
      max_function_literal_id_(kFunctionLiteralIdInvalid),
      character_stream_(nullptr),
      ast_value_factory_(nullptr),
      ast_string_constants_(nullptr),
      function_name_(nullptr),
      runtime_call_stats_(nullptr),
      source_range_map_(nullptr),
      literal_(nullptr) {
  if (flags.block_coverage_enabled()) {
    AllocateSourceRangeMap();
  }
  set_language_mode(flags.outer_language_mode());
}

ParseInfo::ParseInfo(Isolate* isolate, UnoptimizedCompileFlags flags)
    : ParseInfo(isolate->allocator(), flags) {
  set_hash_seed(HashSeed(isolate));
  set_stack_limit(isolate->stack_guard()->real_climit());
  set_runtime_call_stats(isolate->counters()->runtime_call_stats());
  set_logger(isolate->logger());
  set_ast_string_constants(isolate->ast_string_constants());
  if (isolate->compiler_dispatcher()->IsEnabled()) {
    parallel_tasks_.reset(new ParallelTasks(isolate->compiler_dispatcher()));
  }
}

ParseInfo::ParseInfo(Isolate* isolate, SharedFunctionInfo shared)
    : ParseInfo(isolate, shared, UnoptimizedCompileFlags(isolate, shared)) {}

ParseInfo::ParseInfo(Isolate* isolate, SharedFunctionInfo shared,
                     UnoptimizedCompileFlags flags)
    : ParseInfo(isolate, flags) {
  // Do not support re-parsing top-level function of a wrapped script.
  // TODO(yangguo): consider whether we need a top-level function in a
  //                wrapped script at all.
  DCHECK_IMPLIES(is_toplevel(), !Script::cast(shared.script()).is_wrapped());

  set_start_position(shared.StartPosition());
  set_end_position(shared.EndPosition());
  function_literal_id_ = shared.function_literal_id();

  Script script = Script::cast(shared.script());
  CheckFlagsForFunctionFromScript(script);

  if (shared.is_wrapped()) {
    DCHECK(script.is_wrapped());
    set_wrapped_arguments(handle(script.wrapped_arguments(), isolate));
  }

  if (shared.HasOuterScopeInfo()) {
    set_outer_scope_info(handle(shared.GetOuterScopeInfo(), isolate));
  }
}

ParseInfo::ParseInfo(Isolate* isolate, Script script)
    : ParseInfo(isolate, script, UnoptimizedCompileFlags(isolate, script)) {}

ParseInfo::ParseInfo(Isolate* isolate, Script script,
                     UnoptimizedCompileFlags flags)
    : ParseInfo(isolate, flags) {
  if (script.is_wrapped()) {
    DCHECK_EQ(function_syntax_kind(), FunctionSyntaxKind::kWrapped);
    set_wrapped_arguments(handle(script.wrapped_arguments(), isolate));
  }
}

// static
std::unique_ptr<ParseInfo> ParseInfo::FromParent(
    const ParseInfo* outer_parse_info, AccountingAllocator* zone_allocator,
    const FunctionLiteral* literal, const AstRawString* function_name) {
  // Replicate the flags of the outer_parse_info and setup the function-specific
  // flags.
  UnoptimizedCompileFlags flags = outer_parse_info->flags_;
  flags.SetFlagsFromFunction(literal);

  std::unique_ptr<ParseInfo> result(new ParseInfo(zone_allocator, flags));

  // Replicate shared state of the outer_parse_info.
  result->set_logger(outer_parse_info->logger());
  result->set_ast_string_constants(outer_parse_info->ast_string_constants());
  result->set_hash_seed(outer_parse_info->hash_seed());

  DCHECK_EQ(outer_parse_info->parameters_end_pos(), kNoSourcePosition);
  DCHECK_NULL(outer_parse_info->extension());
  DCHECK(outer_parse_info->maybe_outer_scope_info().is_null());

  // Clone the function_name AstRawString into the ParseInfo's own
  // AstValueFactory.
  const AstRawString* cloned_function_name =
      result->GetOrCreateAstValueFactory()->CloneFromOtherFactory(
          function_name);

  // Setup function specific details.
  DCHECK(!literal->is_toplevel());
  result->set_function_name(cloned_function_name);
  result->set_start_position(literal->start_position());
  result->set_end_position(literal->end_position());
  result->set_function_literal_id(literal->function_literal_id());

  return result;
}

ParseInfo::~ParseInfo() = default;

DeclarationScope* ParseInfo::scope() const { return literal()->scope(); }

template <typename LocalIsolate>
Handle<Script> ParseInfo::CreateScript(LocalIsolate* isolate,
                                       Handle<String> source,
                                       ScriptOriginOptions origin_options,
                                       NativesFlag natives) {
  // Create a script object describing the script to be compiled.
  DCHECK_GE(script_id(), 0);
  Handle<Script> script =
      isolate->factory()->NewScriptWithId(source, script_id());
  if (isolate->NeedsSourcePositionsForProfiling()) {
    Script::InitLineEnds(isolate, script);
  }
  switch (natives) {
    case EXTENSION_CODE:
      script->set_type(Script::TYPE_EXTENSION);
      break;
    case INSPECTOR_CODE:
      script->set_type(Script::TYPE_INSPECTOR);
      break;
    case NOT_NATIVES_CODE:
      break;
  }
  script->set_origin_options(origin_options);
  script->set_is_repl_mode(is_repl_mode());
  if (is_wrapped_as_function()) {
    script->set_wrapped_arguments(*wrapped_arguments());
  } else if (is_eval()) {
    script->set_compilation_type(Script::COMPILATION_TYPE_EVAL);
  }

  CheckFlagsForToplevelCompileFromScript(*script,
                                         isolate->is_collecting_type_profile());
  return script;
}

template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Handle<Script> ParseInfo::CreateScript(Isolate* isolate,
                                           Handle<String> source,
                                           ScriptOriginOptions origin_options,
                                           NativesFlag natives);
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Handle<Script> ParseInfo::CreateScript(OffThreadIsolate* isolate,
                                           Handle<String> source,
                                           ScriptOriginOptions origin_options,
                                           NativesFlag natives);

AstValueFactory* ParseInfo::GetOrCreateAstValueFactory() {
  if (!ast_value_factory_.get()) {
    ast_value_factory_.reset(
        new AstValueFactory(zone(), ast_string_constants(), hash_seed()));
  }
  return ast_value_factory();
}

void ParseInfo::AllocateSourceRangeMap() {
  DCHECK(block_coverage_enabled());
  DCHECK_NULL(source_range_map());
  set_source_range_map(new (zone()) SourceRangeMap(zone()));
}

void ParseInfo::ResetCharacterStream() { character_stream_.reset(); }

void ParseInfo::set_character_stream(
    std::unique_ptr<Utf16CharacterStream> character_stream) {
  DCHECK_NULL(character_stream_);
  character_stream_.swap(character_stream);
}

void ParseInfo::CheckFlagsForToplevelCompileFromScript(
    Script script, bool is_collecting_type_profile) {
  CheckFlagsForFunctionFromScript(script);
  DCHECK(allow_lazy_parsing());
  DCHECK(is_toplevel());
  DCHECK_EQ(collect_type_profile(),
            is_collecting_type_profile && script.IsUserJavaScript());
  DCHECK_EQ(is_repl_mode(), script.is_repl_mode());

  if (script.is_wrapped()) {
    DCHECK_EQ(function_syntax_kind(), FunctionSyntaxKind::kWrapped);
    DCHECK_EQ(*wrapped_arguments(), script.wrapped_arguments());
  }
}

void ParseInfo::CheckFlagsForFunctionFromScript(Script script) {
  DCHECK_EQ(script_id(), script.id());
  // We set "is_eval" for wrapped scripts to get an outer declaration scope.
  // This is a bit hacky, but ok since we can't be both eval and wrapped.
  DCHECK_EQ(is_eval() && !script.is_wrapped(),
            script.compilation_type() == Script::COMPILATION_TYPE_EVAL);
  DCHECK_EQ(is_module(), script.origin_options().IsModule());
  DCHECK_IMPLIES(block_coverage_enabled() && script.IsUserJavaScript(),
                 source_range_map() != nullptr);
}

void ParseInfo::ParallelTasks::Enqueue(ParseInfo* outer_parse_info,
                                       const AstRawString* function_name,
                                       FunctionLiteral* literal) {
  base::Optional<CompilerDispatcher::JobId> job_id =
      dispatcher_->Enqueue(outer_parse_info, function_name, literal);
  if (job_id) {
    enqueued_jobs_.emplace_front(std::make_pair(literal, *job_id));
  }
}

}  // namespace internal
}  // namespace v8
