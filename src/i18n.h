// Copyright 2013 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// limitations under the License.

#ifndef V8_I18N_H_
#define V8_I18N_H_

#include "src/base/timezone-cache.h"
#include "src/objects.h"
#include "unicode/uversion.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace U_ICU_NAMESPACE {
class BreakIterator;
class Collator;
class DecimalFormat;
class SimpleDateFormat;
class TimeZone;
class UnicodeString;
}

namespace v8 {
namespace internal {

class JSIntlDateTimeFormat : public JSObject {
 public:
  DECL_ACCESSORS(simple_date_format, icu::SimpleDateFormat)

  static MaybeHandle<JSIntlDateTimeFormat> New(Isolate* isolate,
                                               Handle<String> locale,
                                               Handle<JSObject> options,
                                               Handle<JSObject> resolved);

  DECLARE_CAST(JSIntlDateTimeFormat)
  DECLARE_VERIFIER(JSIntlDateTimeFormat)

  static const int kSimpleDateFormat = JSObject::kHeaderSize;
  static const int kSize = kSimpleDateFormat + kPointerSize;

 private:
  static void Delete(const v8::WeakCallbackInfo<void>& data);

  DISALLOW_IMPLICIT_CONSTRUCTORS(JSIntlDateTimeFormat);
};

class JSIntlNumberFormat : public JSObject {
 public:
  DECL_ACCESSORS(decimal_format, icu::DecimalFormat)

  static MaybeHandle<JSIntlNumberFormat> New(Isolate* isolate,
                                             Handle<String> locale,
                                             Handle<JSObject> options,
                                             Handle<JSObject> resolved);

  DECLARE_CAST(JSIntlNumberFormat)
  DECLARE_VERIFIER(JSIntlNumberFormat)

  static const int kDecimalFormat = JSObject::kHeaderSize;
  static const int kSize = kDecimalFormat + kPointerSize;

 private:
  static void Delete(const v8::WeakCallbackInfo<void>& data);

  DISALLOW_IMPLICIT_CONSTRUCTORS(JSIntlNumberFormat);
};

class JSIntlCollator : public JSObject {
 public:
  DECL_ACCESSORS(collator, icu::Collator)

  static MaybeHandle<JSIntlCollator> New(Isolate* isolate,
                                         Handle<String> locale,
                                         Handle<JSObject> options,
                                         Handle<JSObject> resolved);

  DECLARE_CAST(JSIntlCollator)
  DECLARE_VERIFIER(JSIntlCollator)

  static const int kCollator = JSObject::kHeaderSize;
  static const int kSize = kCollator + kPointerSize;

 private:
  static void Delete(const v8::WeakCallbackInfo<void>& data);

  DISALLOW_IMPLICIT_CONSTRUCTORS(JSIntlCollator);
};

class JSIntlV8BreakIterator : public JSObject {
 public:
  DECL_ACCESSORS(break_iterator, icu::BreakIterator)
  DECL_ACCESSORS(unicode_string, icu::UnicodeString)

  static MaybeHandle<JSIntlV8BreakIterator> New(Isolate* isolate,
                                                Handle<String> locale,
                                                Handle<JSObject> options,
                                                Handle<JSObject> resolved);

  DECLARE_CAST(JSIntlV8BreakIterator)
  DECLARE_VERIFIER(JSIntlV8BreakIterator)

  static const int kBreakIterator = JSObject::kHeaderSize;
  static const int kUnicodeString = kBreakIterator + kPointerSize;
  static const int kSize = kUnicodeString + kPointerSize;

 private:
  static void Delete(const v8::WeakCallbackInfo<void>& data);

  DISALLOW_IMPLICIT_CONSTRUCTORS(JSIntlV8BreakIterator);
};

const UChar* GetUCharBufferFromFlat(const String::FlatContent& flat,
                                    std::unique_ptr<uc16[]>* dest,
                                    int32_t length);
MUST_USE_RESULT Object* LocaleConvertCase(Handle<String> s, Isolate* isolate,
                                          bool is_to_upper, const char* lang);
MUST_USE_RESULT Object* ConvertToLower(Handle<String> s, Isolate* isolate);
MUST_USE_RESULT Object* ConvertToUpper(Handle<String> s, Isolate* isolate);
MUST_USE_RESULT Object* ConvertCase(Handle<String> s, bool is_upper,
                                    Isolate* isolate);

// ICUTimezoneCache calls out to ICU for TimezoneCache
// functionality in a straightforward way.
class ICUTimezoneCache : public base::TimezoneCache {
 public:
  ICUTimezoneCache();

  ~ICUTimezoneCache() override;

  const char* LocalTimezone(double time_ms) override;

  double DaylightSavingsOffset(double time_ms) override;

  double LocalTimeOffset() override;

  void Clear() override;

 private:
  icu::TimeZone* GetTimeZone();

  bool GetOffsets(double time_ms, int32_t* raw_offset, int32_t* dst_offset);

  icu::TimeZone* timezone_;

  static const int32_t kMaxTimezoneChars = 100;
  char timezone_name_[kMaxTimezoneChars];
  char dst_timezone_name_[kMaxTimezoneChars];
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_I18N_H_
