// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/logging/counters.h"
#include "src/objects/js-shadow-realms-inl.h"

namespace v8 {
namespace internal {

BUILTIN(ShadowRealmConstructor) {
  HandleScope scope(isolate);
  if (args.new_target()->IsUndefined(isolate)) {  // [[Call]]
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kConstructorNotFunction,
                              isolate->factory()->ShadowRealm_string()));
  }
  // [[Construct]]
  Handle<JSFunction> target = args.target();
  Handle<JSReceiver> new_target = Handle<JSReceiver>::cast(args.new_target());

  Handle<Map> map;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, map, JSFunction::GetDerivedMap(isolate, target, new_target));

  Handle<JSShadowRealm> shadow_realm = Handle<JSShadowRealm>::cast(
      isolate->factory()->NewFastOrSlowJSObjectFromMap(map));

  ExtensionConfiguration extensions;
  Handle<Context> context = isolate->bootstrapper()->CreateEnvironment(
      MaybeHandle<JSGlobalProxy>(), Local<ObjectTemplate>(), &extensions, 0,
      DeserializeEmbedderFieldsCallback(), nullptr);
  DCHECK(context->IsNativeContext());
  Handle<NativeContext> native_context = Handle<NativeContext>::cast(context);

  shadow_realm->set_native_context(*native_context);
  return *shadow_realm;
}

BUILTIN(ShadowRealmPrototypeEvaluate) {
  HandleScope scope(isolate);
  if (!args.new_target()->IsUndefined(isolate)) {  // [[Construct]]
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kConstructorNotFunction,
                              isolate->factory()->ShadowRealm_string()));
  }
  // [[Call]]
  return ReadOnlyRoots(isolate).undefined_value();
}

BUILTIN(ShadowRealmPrototypeImportValue) {
  HandleScope scope(isolate);
  if (!args.new_target()->IsUndefined(isolate)) {  // [[Construct]]
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kConstructorNotFunction,
                              isolate->factory()->ShadowRealm_string()));
  }
  // [[Call]]
  return ReadOnlyRoots(isolate).undefined_value();
}

}  // namespace internal
}  // namespace v8
