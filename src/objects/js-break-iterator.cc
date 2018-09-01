// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-break-iterator.h"

#include "src/objects/intl-objects-inl.h"
#include "src/objects/intl-objects.h"
#include "unicode/brkiter.h"

namespace v8 {
namespace internal {

MaybeHandle<JSV8BreakIterator> JSV8BreakIterator::InitializeBreakIterator(
    Isolate* isolate, Handle<JSV8BreakIterator> break_iterator,
    Handle<Object> locales, Handle<Object> options) {}

Handle<JSObject> JSV8BreakIterator::ResolvedOptions(
    Isolate* isolate, Handle<JSCollator> collator) {}

icu::BreakIterator* JSV8BreakIterator::UnpackBreakIterator(
    Handle<JSV8BreakIterator> obj) {
  return Managed<icu::BreakIterator>::cast(obj->break_iterator())->raw();
}

void JSV8BreakIterator::DeleteBreakIterator(
    const v8::WeakCallbackInfo<void>& data) {
  delete reinterpret_cast<icu::BreakIterator*>(data.GetInternalField(0));
  delete reinterpret_cast<icu::UnicodeString*>(data.GetInternalField(1));
  GlobalHandles::Destroy(reinterpret_cast<Object**>(data.GetParameter()));
}

void JSV8BreakIterator::AdoptText(
    Isolate* isolate, Handle<JSV8BreakIterator> break_iterator_holder,
    Handle<String> text) {
  icu::BreakIterator* break_iterator =
      break_iterator_holder->break_iterator()->raw();
  CHECK_NOT_NULL(break_iterator);

  icu::UnicodeString* u_text = break_iterator_holder->unicode_string()->raw();
  delete u_text;

  int length = text->length();
  text = String::Flatten(isolate, text);
  DisallowHeapAllocation no_gc;
  String::FlatContent flat = text->GetFlatContent();
  std::unique_ptr<uc16[]> sap;
  const UChar* text_value = GetUCharBufferFromFlat(flat, &sap, length);
  u_text = new icu::UnicodeString(text_value, length);

  Handle<Managed<icu::UnicodeString>> managed_u_text =
      Managed<icu::UnicodeString>::FromRawPtr(isolate, sizeof u_text, u_text);
  break_iterator_holder->set_unicode_string(*managed_u_text);

  break_iterator->setText(*u_text);
}

}  // namespace internal
}  // namespace v8
