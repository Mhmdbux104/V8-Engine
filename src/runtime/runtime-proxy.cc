// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/runtime/runtime-utils.h"

#include "src/arguments.h"
#include "src/elements.h"
#include "src/factory.h"
#include "src/isolate-inl.h"
#include "src/objects-inl.h"
#include "src/property-descriptor.h"

namespace v8 {
namespace internal {


RUNTIME_FUNCTION(Runtime_IsJSProxy) {
  SealHandleScope shs(isolate);
  DCHECK_EQ(1, args.length());
  CONVERT_ARG_CHECKED(Object, obj, 0);
  return isolate->heap()->ToBoolean(obj->IsJSProxy());
}


RUNTIME_FUNCTION(Runtime_JSProxyGetHandler) {
  SealHandleScope shs(isolate);
  DCHECK_EQ(1, args.length());
  CONVERT_ARG_CHECKED(JSProxy, proxy, 0);
  return proxy->handler();
}


RUNTIME_FUNCTION(Runtime_JSProxyGetTarget) {
  SealHandleScope shs(isolate);
  DCHECK_EQ(1, args.length());
  CONVERT_ARG_CHECKED(JSProxy, proxy, 0);
  return proxy->target();
}


RUNTIME_FUNCTION(Runtime_JSProxyRevoke) {
  HandleScope scope(isolate);
  DCHECK_EQ(1, args.length());
  CONVERT_ARG_HANDLE_CHECKED(JSProxy, proxy, 0);
  JSProxy::Revoke(proxy);
  return isolate->heap()->undefined_value();
}

RUNTIME_FUNCTION(Runtime_GetPropertyWithReceiver) {
  HandleScope scope(isolate);

  DCHECK_EQ(3, args.length());
  CONVERT_ARG_HANDLE_CHECKED(JSReceiver, holder, 0);
  CONVERT_ARG_HANDLE_CHECKED(Object, name, 1);
  CONVERT_ARG_HANDLE_CHECKED(Object, receiver, 2);

  bool success;
  LookupIterator it = LookupIterator::PropertyOrElement(isolate, receiver, name,
                                                        &success, holder);
  if (!success) {
    DCHECK(isolate->has_pending_exception());
    return isolate->heap()->exception();
  }
  RETURN_RESULT_OR_FAILURE(isolate, Object::GetProperty(&it));
}

RUNTIME_FUNCTION(Runtime_SetPropertyWithReceiver) {
  HandleScope scope(isolate);

  DCHECK_EQ(5, args.length());
  CONVERT_ARG_HANDLE_CHECKED(JSReceiver, holder, 0);
  CONVERT_ARG_HANDLE_CHECKED(Object, name, 1);
  CONVERT_ARG_HANDLE_CHECKED(Object, value, 2);
  CONVERT_ARG_HANDLE_CHECKED(Object, receiver, 3);
  CONVERT_LANGUAGE_MODE_ARG_CHECKED(language_mode, 4);

  bool success;
  LookupIterator it = LookupIterator::PropertyOrElement(isolate, receiver, name,
                                                        &success, holder);

  Maybe<bool> result = Object::SetSuperProperty(
      &it, value, language_mode, Object::MAY_BE_STORE_FROM_KEYED);
  MAYBE_RETURN(result, isolate->heap()->exception());
  return *isolate->factory()->ToBoolean(result.FromJust());
}

RUNTIME_FUNCTION(Runtime_CheckProxyGetSetTrapResult) {
  HandleScope scope(isolate);

  DCHECK_EQ(4, args.length());
  CONVERT_ARG_HANDLE_CHECKED(Name, name, 0);
  CONVERT_ARG_HANDLE_CHECKED(JSReceiver, target, 1);
  CONVERT_ARG_HANDLE_CHECKED(Object, trap_result, 2);
  CONVERT_NUMBER_CHECKED(int64_t, access_kind, Int64, args[3]);

  RETURN_RESULT_OR_FAILURE(isolate, JSProxy::CheckGetSetTrapResult(
                                        isolate, name, target, trap_result,
                                        JSProxy::AccessKind(access_kind)));
}

RUNTIME_FUNCTION(Runtime_CheckProxyHasTrap) {
  HandleScope scope(isolate);

  DCHECK_EQ(2, args.length());
  CONVERT_ARG_HANDLE_CHECKED(Name, name, 0);
  CONVERT_ARG_HANDLE_CHECKED(JSReceiver, target, 1);

  Maybe<bool> result = JSProxy::CheckHasTrap(isolate, name, target);
  if (!result.IsJust()) return isolate->heap()->exception();
  return isolate->heap()->ToBoolean(result.FromJust());
}

RUNTIME_FUNCTION(Runtime_GetOwnPropertyDescriptor) {
  HandleScope scope(isolate);

  DCHECK_EQ(2, args.length());

  // 1. Let obj be ? ToObject(O).
  CONVERT_ARG_HANDLE_CHECKED(Object, object, 0);
  Handle<JSReceiver> receiver;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, receiver,
                                     Object::ToObject(isolate, object));

  // 2. Let key be ? ToPropertyKey(P).
  CONVERT_ARG_HANDLE_CHECKED(Object, property, 1);
  Handle<Name> key;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, key,
                                     Object::ToName(isolate, property));

  // 3. Let desc be ? obj.[[GetOwnProperty]](key).
  PropertyDescriptor desc;
  Maybe<bool> found =
      JSReceiver::GetOwnPropertyDescriptor(isolate, receiver, key, &desc);
  MAYBE_RETURN(found, isolate->heap()->exception());
  // 4. Return FromPropertyDescriptor(desc).
  if (!found.FromJust()) return isolate->heap()->undefined_value();
  return *desc.ToObject(isolate);
}

RUNTIME_FUNCTION(Runtime_ToPropertyDescriptor) {
  HandleScope scope(isolate);

  DCHECK_EQ(1, args.length());
  CONVERT_ARG_HANDLE_CHECKED(Object, object, 0);

  PropertyDescriptor descriptor;
  // TODO(mslekova): da ne go mestim ot ediniq krachol v drugiq?
  bool result =
      PropertyDescriptor::ToPropertyDescriptor(isolate, object, &descriptor);
  if (!result) {
    DCHECK(isolate->has_pending_exception());
    return isolate->heap()->exception();
  }
  return *descriptor.ToObject(isolate);
}

RUNTIME_FUNCTION(Runtime_PropertyDescriptorToAttributes) {
  HandleScope scope(isolate);

  DCHECK_EQ(1, args.length());
  CONVERT_ARG_HANDLE_CHECKED(Object, object, 0);

  PropertyDescriptor descriptor;
  // TODO(mslekova): da ne go mestim ot ediniq krachol v drugiq?
  bool result =
      PropertyDescriptor::ToPropertyDescriptor(isolate, object, &descriptor);
  if (!result) {
    DCHECK(isolate->has_pending_exception());
    return isolate->heap()->exception();
  }
  PropertyAttributes attributes = descriptor.ToAttributes();
  return Smi::FromInt(attributes);
}

RUNTIME_FUNCTION(Runtime_CompletePropertyDescriptor) {
  HandleScope scope(isolate);

  DCHECK_EQ(1, args.length());
  CONVERT_ARG_HANDLE_CHECKED(Object, desc, 0);

  PropertyDescriptor descriptor;
  bool result =
      PropertyDescriptor::ToPropertyDescriptor(isolate, desc, &descriptor);
  if (!result) {
    DCHECK(isolate->has_pending_exception());
    return isolate->heap()->exception();
  }
  PropertyDescriptor::CompletePropertyDescriptor(isolate, &descriptor);
  return *descriptor.ToObject(isolate);
}

RUNTIME_FUNCTION(Runtime_IsCompatiblePropertyDescriptor) {
  HandleScope scope(isolate);

  DCHECK_EQ(4, args.length());
  CONVERT_SMI_ARG_CHECKED(extensible, 0);
  CONVERT_ARG_HANDLE_CHECKED(Object, desc, 1);
  CONVERT_ARG_HANDLE_CHECKED(Smi, details, 2);
  CONVERT_ARG_HANDLE_CHECKED(Name, property_name, 3);

  PropertyDescriptor descriptor;
  bool result1 =
      PropertyDescriptor::ToPropertyDescriptor(isolate, desc, &descriptor);
  if (!result1) {
    DCHECK(isolate->has_pending_exception());
    return isolate->heap()->exception();
  }

  PropertyDescriptor current_descriptor;
  current_descriptor.FromAttributes(PropertyDetails(*details).attributes());
  PropertyDescriptor::CompletePropertyDescriptor(isolate, &descriptor);

  Maybe<bool> maybe_result = JSReceiver::IsCompatiblePropertyDescriptor(
      isolate, (extensible == 1), &descriptor, &current_descriptor,
      property_name, Object::DONT_THROW);
  bool result = maybe_result.FromJust();
  return *isolate->factory()->ToBoolean(result);
}

RUNTIME_FUNCTION(Runtime_GetOwnProperty) {
  HandleScope scope(isolate);

  DCHECK_EQ(2, args.length());
  CONVERT_ARG_HANDLE_CHECKED(JSReceiver, object, 0);
  CONVERT_ARG_HANDLE_CHECKED(Object, name, 1);

  PropertyDescriptor descriptor;
  Maybe<bool> did_get_descriptor =
      JSReceiver::GetOwnPropertyDescriptor(isolate, object, name, &descriptor);
  CHECK(did_get_descriptor.FromJust());
  if (descriptor.has_value()) {
    return *descriptor.value();
  } else if (descriptor.has_get()) {
    return *descriptor.get();
  } else {
    UNREACHABLE();
    return isolate->heap()->undefined_value();
  }
}

}  // namespace internal
}  // namespace v8
