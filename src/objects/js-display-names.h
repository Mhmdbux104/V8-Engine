// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#ifndef V8_OBJECTS_JS_DISPLAY_NAMES_H_
#define V8_OBJECTS_JS_DISPLAY_NAMES_H_

#include <set>
#include <string>

#include "src/heap/factory.h"
#include "src/isolate.h"
#include "src/objects.h"
#include "src/objects/managed.h"
#include "unicode/uversion.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

struct ULocaleDisplayNames;

namespace v8 {
namespace internal {

// A class to close the uldn in C++
class ICUDisplayNamesWrapper;

class JSDisplayNames : public JSObject {
 public:
  // Initializes display names with properties derived from input
  // locales and options.
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSDisplayNames> Initialize(
      Isolate* isolate, Handle<JSDisplayNames> display_names,
      Handle<Object> locales, Handle<Object> options);

  V8_WARN_UNUSED_RESULT static Handle<JSObject> ResolvedOptions(
      Isolate* isolate, Handle<JSDisplayNames> display_names);

  V8_WARN_UNUSED_RESULT static MaybeHandle<String> Language(
      Isolate* isolate, Handle<JSDisplayNames> display_names,
      Handle<String> code);

  V8_WARN_UNUSED_RESULT static MaybeHandle<String> Locale(
      Isolate* isolate, Handle<JSDisplayNames> display_names,
      Handle<String> code);

  V8_WARN_UNUSED_RESULT static MaybeHandle<String> Region(
      Isolate* isolate, Handle<JSDisplayNames> display_names,
      Handle<String> code);

  V8_WARN_UNUSED_RESULT static MaybeHandle<String> Script(
      Isolate* isolate, Handle<JSDisplayNames> display_names,
      Handle<String> code);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSArray> SupportedLanguagesOf(
      Isolate* isolate, Handle<Object> type);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSArray> SupportedRegionsOf(
      Isolate* isolate, Handle<Object> type);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSArray> SupportedScriptsOf(
      Isolate* isolate);

  void set_flags(int dummy) {}

  static std::set<std::string> GetAvailableLocales();

  DECL_CAST(JSDisplayNames)

  // DisplayNames accessors.
  DECL_ACCESSORS(u_locale_display_names, Managed<ICUDisplayNamesWrapper>)

  DECL_PRINTER(JSDisplayNames)
  DECL_VERIFIER(JSDisplayNames)

  // Layout description.
#define JS_DISPLAY_NAMES_FIELDS(V)           \
  V(kULocaleDisplayNamesOffset, kTaggedSize) \
  /* Header size. */                         \
  V(kSize, 0)

  DEFINE_FIELD_OFFSET_CONSTANTS(JSObject::kHeaderSize, JS_DISPLAY_NAMES_FIELDS)
#undef JS_DISPLAY_NAMES_FIELDS

  OBJECT_CONSTRUCTORS(JSDisplayNames, JSObject);
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_DISPLAY_NAMES_H_
