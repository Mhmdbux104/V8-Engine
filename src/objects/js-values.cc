// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-values.h"

#include "src/objects/js-value-iterator.h"
#include "src/objects/js-values-inl.h"

namespace v8 {
namespace internal {

MaybeHandle<JSValueIterator> JSValues::Iterator(Isolate* isolate,
                                                Handle<JSValues> values) {
  return JSValueIterator::Create(isolate, values->key());
}

MaybeHandle<JSValues> JSValues::Create(Isolate* isolate, Key key) {
  // 1. Let internalSlotsList be « [[List]] ».
  // 2. Let values be ! OrdinaryObjectCreate(%Values.prototype%,
  // internalSlotsList).
  Handle<Map> map(isolate->native_context()->intl_values_map(), isolate);
  Handle<JSObject> result = isolate->factory()->NewJSObjectFromMap(map);

  Handle<JSValues> values = Handle<JSValues>::cast(result);
  values->set_flags(0);

  // 3. Set values.[[List]] to list.
  values->set_key(key);

  // 4.Return values.
  return values;
}

Maybe<JSValues::Key> JSValues::ConvertKey(const std::string& key) {
  if (key == "calendar") return Just(JSValues::Key::kCalendar);
  if (key == "collation") return Just(JSValues::Key::kCollation);
  if (key == "currency") return Just(JSValues::Key::kCurrency);
  if (key == "numberingSystem") return Just(JSValues::Key::kNumberingSystem);
  if (key == "timeZone") return Just(JSValues::Key::kTimeZone);
  if (key == "unit") return Just(JSValues::Key::kUnit);
  return Nothing<Key>();
}

Handle<String> JSValues::KeyAsString(Isolate* isolate) const {
  Factory* factory = isolate->factory();
  switch (key()) {
    case Key::kCalendar:
      return factory->calendar_string();
    case Key::kCollation:
      return factory->collation_string();
    case Key::kCurrency:
      return factory->currency_string();
    case Key::kNumberingSystem:
      return factory->numberingSystem_string();
    case Key::kTimeZone:
      return factory->timeZone_string();
    case Key::kUnit:
      return factory->unit_string();
  }
  UNREACHABLE();
}

}  // namespace internal
}  // namespace v8
