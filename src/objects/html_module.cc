// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <unordered_map>
#include <unordered_set>

#include "src/objects/html_module.h"

#include "src/accessors.h"
#include "src/api-inl.h"
#include "src/ast/modules.h"
#include "src/objects-inl.h"
#include "src/objects/hash-table-inl.h"
#include "src/objects/js-generator-inl.h"
#include "src/objects/module-inl.h"
#include "src/objects/resolve_set.h"

namespace v8 {
namespace internal {

bool HTMLModule::PrepareInstantiate(Isolate* isolate, Handle<Module> module,
                                    v8::Local<v8::Context> context,
                                    v8::Module::ResolveCallback callback) {
  DCHECK_EQ(module->type(), kHTML);
  DCHECK_NE(module->status(), kEvaluating);
  DCHECK_NE(module->status(), kInstantiating);
  if (module->status() >= kPreInstantiating) return true;
  module->SetStatus(kPreInstantiating);
  STACK_CHECK(isolate, false);

  // Obtain requested modules.
  Handle<FixedArray> script_entries(module->script_entries(), isolate);
  Handle<FixedArray> requested_modules(module->requested_modules(), isolate);
  for (int i = 0, length = script_entries->length(); i < length; ++i) {
    Handle<HTMLModuleScriptEntry> script_entry(
        HTMLModuleScriptEntry::cast(script_entries->get(i)), isolate);
    Handle<Module> requested_module;
    if (script_entry->is_inline()) {
      // The script_entry already contains the module record -- we'll just copy
      // it over to requested_modules.
      requested_module =
          Handle<Module>(Module::cast(script_entry->module_record()), isolate);
    } else {
      // Call back into Blink to resolve the URL to a module record.
      Handle<String> specifier(String::cast(script_entry->source_name()),
                               isolate);
      v8::Local<v8::Module> api_requested_module;
      if (!callback(context, v8::Utils::ToLocal(specifier),
                    v8::Utils::ToLocal(module))
               .ToLocal(&api_requested_module)) {
        isolate->PromoteScheduledException();
        return false;
      }
      requested_module = Utils::OpenHandle(*api_requested_module);
    }
    requested_modules->set(i, *requested_module);
  }

  // Recurse.
  for (int i = 0, length = requested_modules->length(); i < length; ++i) {
    Handle<Module> requested_module(Module::cast(requested_modules->get(i)),
                                    isolate);
    if (!Module::PrepareInstantiate(isolate, requested_module, context,
                                    callback)) {
      return false;
    }
  }

  DCHECK_EQ(module->status(), kPreInstantiating);
  return true;
}

bool HTMLModule::FinishInstantiate(Isolate* isolate, Handle<Module> module,
                                   ZoneForwardList<Handle<Module>>* stack,
                                   unsigned* dfs_index, Zone* zone) {
  DCHECK_EQ(module->type(), kHTML);
  DCHECK_NE(module->status(), kEvaluating);
  if (module->status() >= kInstantiating) return true;
  DCHECK_EQ(module->status(), kPreInstantiating);
  STACK_CHECK(isolate, false);

  module->SetStatus(kInstantiating);
  module->set_dfs_index(*dfs_index);
  module->set_dfs_ancestor_index(*dfs_index);
  stack->push_front(module);
  (*dfs_index)++;

  // Recurse.
  Handle<FixedArray> requested_modules(module->requested_modules(), isolate);
  for (int i = 0, length = requested_modules->length(); i < length; ++i) {
    Handle<Module> requested_module(Module::cast(requested_modules->get(i)),
                                    isolate);
    if (!Module::FinishInstantiate(isolate, requested_module, stack, dfs_index,
                                   zone)) {
      return false;
    }

    DCHECK_NE(requested_module->status(), kEvaluating);
    DCHECK_GE(requested_module->status(), kInstantiating);
    SLOW_DCHECK(
        // {requested_module} is instantiating iff it's on the {stack}.
        (requested_module->status() == kInstantiating) ==
        std::count_if(stack->begin(), stack->end(), [&](Handle<Module> m) {
          return *m == *requested_module;
        }));

    if (requested_module->status() == kInstantiating) {
      module->set_dfs_ancestor_index(
          std::min(module->dfs_ancestor_index(),
                   requested_module->dfs_ancestor_index()));
    }
  }

  return MaybeTransitionComponent(isolate, module, stack, kInstantiated);
}

MaybeHandle<Cell> HTMLModule::ResolveExport(
    Isolate* isolate, Handle<Module> module, Handle<String> module_specifier,
    Handle<String> export_name, MessageLocation loc, bool must_resolve,
    Module::ResolveSet* resolve_set) {
  DCHECK_EQ(module->type(), kHTML);
  DCHECK_GE(module->status(), kPreInstantiating);
  DCHECK_NE(module->status(), kEvaluating);
  Handle<Object> object(module->exports()->Lookup(export_name), isolate);
  if (object->IsCell()) {
    // Already resolved (e.g. because it's a local export).
    return Handle<Cell>::cast(object);
  }

  // Check for cycle before recursing.
  {
    // Attempt insertion with a null string set.
    auto result = resolve_set->insert({module, nullptr});
    UnorderedStringSet*& name_set = result.first->second;
    if (result.second) {
      // |module| wasn't in the map previously, so allocate a new name set.
      Zone* zone = resolve_set->zone();
      name_set =
          new (zone->New(sizeof(UnorderedStringSet))) UnorderedStringSet(zone);
    } else if (name_set->count(export_name)) {
      // Cycle detected.
      if (must_resolve) {
        return isolate->Throw<Cell>(
            isolate->factory()->NewSyntaxError(
                MessageTemplate::kCyclicModuleDependency, export_name,
                module_specifier),
            &loc);
      }
      return MaybeHandle<Cell>();
    }
    name_set->insert(export_name);
  }

  DCHECK(object->IsTheHole(isolate));
  Handle<Cell> result_from_inline_script_modules;
  if (HTMLModule::ResolveExportUsingInlineScriptModules(
          isolate, module, module_specifier, export_name, loc, false,
          resolve_set)
          .ToHandle(&result_from_inline_script_modules)) {
    return result_from_inline_script_modules;
  } else if (isolate->has_pending_exception()) {
    return MaybeHandle<Cell>();
  }

  if (export_name->Equals(ReadOnlyRoots(isolate).default_string())) {
    // If we're looking for the default export and no inline script module
    // specified one, use the HTMLModule's document.
    Handle<Cell> default_export_cell = isolate->factory()->NewCell(
        Handle<Object>(module->document(), isolate));
    Handle<ObjectHashTable> exports(module->exports(), isolate);
    Handle<String> default_string(ReadOnlyRoots(isolate).default_string(),
                                  isolate);
    DCHECK(exports->Lookup(default_string)->IsTheHole(isolate));
    exports =
        ObjectHashTable::Put(exports, default_string, default_export_cell);
    module->set_exports(*exports);
    return default_export_cell;
  }

  // Unresolvable.
  if (must_resolve) {
    return isolate->Throw<Cell>(
        isolate->factory()->NewSyntaxError(MessageTemplate::kUnresolvableExport,
                                           module_specifier, export_name),
        &loc);
  }

  return MaybeHandle<Cell>();
}

MaybeHandle<Cell> HTMLModule::ResolveExportUsingInlineScriptModules(
    Isolate* isolate, Handle<Module> module, Handle<String> module_specifier,
    Handle<String> export_name, MessageLocation loc, bool must_resolve,
    Module::ResolveSet* resolve_set) {
  DCHECK_EQ(module->type(), kHTML);
  // Go through all inline script modules within this HTML Module looking for
  // the given name (as if the HTML Module has an implicit 'export * from
  // <script/>' for each of its inline script modules).  If multiple inlined
  // modules provide the name, make sure they all map it to the same cell.
  Handle<Cell> unique_cell;

  Handle<FixedArray> script_entries(module->script_entries(), isolate);
  for (int i = 0, n = script_entries->length(); i < n; ++i) {
    Handle<HTMLModuleScriptEntry> script_entry(
        HTMLModuleScriptEntry::cast(script_entries->get(i)), isolate);
    if (script_entry->is_inline()) {
      Handle<Module> requested_inline_module(
          Module::cast(script_entry->module_record()), isolate);

      // TODO(HTMLModules): Get a real MessageLocation (this is probably for
      // F12?) Handle<Script> script(module->script(), isolate); MessageLocation
      // new_loc(script, entry->beg_pos(), entry->end_pos());
      MessageLocation new_loc;

      Handle<Cell> cell;
      // TODO(HTMLModules): module_specifier is just used for syntax error
      // strings, so it should make sense to use the HTMLModule's specifier
      // here, even though it's delegating to its script modules.  We should
      // confirm that the console error messages that we get make sense.
      if (Module::ResolveExport(isolate, requested_inline_module,
                                module_specifier, export_name, new_loc,
                                /*must_resolve*/ false, resolve_set)
              .ToHandle(&cell)) {
        if (unique_cell.is_null()) unique_cell = cell;
        if (*unique_cell != *cell) {
          return isolate->Throw<Cell>(isolate->factory()->NewSyntaxError(
                                          MessageTemplate::kAmbiguousExport,
                                          module_specifier, export_name),
                                      &loc);
        }
      } else if (isolate->has_pending_exception()) {
        return MaybeHandle<Cell>();
      }
    }
  }

  if (!unique_cell.is_null()) {
    // Found a unique export for this name.
    Handle<ObjectHashTable> exports(module->exports(), isolate);
    DCHECK(exports->Lookup(export_name)->IsTheHole(isolate));
    exports = ObjectHashTable::Put(exports, export_name, unique_cell);
    module->set_exports(*exports);
    return unique_cell;
  }

  // Unresolvable.
  if (must_resolve) {
    return isolate->Throw<Cell>(
        isolate->factory()->NewSyntaxError(MessageTemplate::kUnresolvableExport,
                                           module_specifier, export_name),
        &loc);
  }
  return MaybeHandle<Cell>();
}

bool HTMLModule::Evaluate(Isolate* isolate, Handle<Module> module,
                          ZoneForwardList<Handle<Module>>* stack,
                          unsigned* dfs_index) {
  DCHECK_EQ(module->type(), kHTML);
  if (module->status() == kErrored) {
    isolate->Throw(module->GetException());
    return false;
  }
  if (module->status() >= kEvaluating) {
    return true;
  }
  DCHECK_EQ(module->status(), kInstantiated);
  STACK_CHECK(isolate, false);

  module->SetStatus(kEvaluating);
  module->set_dfs_index(*dfs_index);
  module->set_dfs_ancestor_index(*dfs_index);
  stack->push_front(module);
  (*dfs_index)++;

  // Recursion.
  Handle<FixedArray> requested_modules(module->requested_modules(), isolate);
  for (int i = 0, length = requested_modules->length(); i < length; ++i) {
    Handle<Module> requested_module(Module::cast(requested_modules->get(i)),
                                    isolate);
    if (!Module::Evaluate(isolate, requested_module, stack, dfs_index)) {
      DCHECK((isolate)->has_pending_exception());
      return false;
    }

    DCHECK_GE(requested_module->status(), kEvaluating);
    DCHECK_NE(requested_module->status(), kErrored);
    SLOW_DCHECK(
        // {requested_module} is evaluating iff it's on the {stack}.
        (requested_module->status() == kEvaluating) ==
        std::count_if(stack->begin(), stack->end(), [&](Handle<Module> m) {
          return *m == *requested_module;
        }));

    if (requested_module->status() == kEvaluating) {
      module->set_dfs_ancestor_index(
          std::min(module->dfs_ancestor_index(),
                   requested_module->dfs_ancestor_index()));
    }
  }

  // Nothing to evaluate for an HTML Module, so just report success.
  return true;
}

}  // namespace internal
}  // namespace v8
