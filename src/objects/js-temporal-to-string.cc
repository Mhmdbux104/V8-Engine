// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iomanip>
#include <sstream>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal.h"

namespace v8 {
namespace internal {

// #sec-temporal-formatsecondsstringpart
const std::string JSTemporal::FormatSecondsStringPart(int32_t second,
                                                      int32_t millisecond,
                                                      int32_t microsecond,
                                                      int32_t nanosecond,
                                                      Precision precision) {
  // 1. Assert: second, millisecond, microsecond and nanosecond are integers.
  // 2. If precision is "minute", return "".
  if (precision == Precision::kMinute) {
    return "";
  }
  // 3. Let secondsString be the string-concatenation of the code unit 0x003A
  // (COLON) and second formatted as a two-digit decimal number, padded to the
  // left with zeroes if necessary.
  std::ostringstream seconds_string;
  seconds_string << ':' << std::setfill('0') << std::setw(2) << second;
  // 4. Let fraction be millisecond × 106 + microsecond × 103 + nanosecond.
  int32_t fraction = millisecond * 1000000 + microsecond * 1000 + nanosecond;

  std::ostringstream fraction_oss;
  int32_t precision_len = 9;
  fraction_oss << std::setfill('0') << std::setw(precision_len)
               << std::to_string(fraction);
  std::string fraction_str = fraction_oss.str();

  // 5. If precision is "auto", then
  if (precision == Precision::kAuto) {
    // a. If fraction is 0, return secondsString.
    if (fraction == 0) return seconds_string.str();

    // b. Set fraction to fraction formatted as a nine-digit decimal number,
    // padded to the left with zeroes if necessary. c. Set fraction to the
    // longest possible substring of fraction starting at position 0 and not
    // ending with the code unit 0x0030 (DIGIT ZERO).
    while (precision_len > 0 && fraction_str[precision_len - 1] == '0') {
      precision_len--;
    }
  } else {
    // a. If precision is 0, return secondsString.
    // b. Set fraction to fraction formatted as a nine-digit decimal number,
    // padded to the left with zeroes if necessary.
    if (precision == Precision::k0) return seconds_string.str();
    // c. Set fraction to the substring of fraction from 0 to precision.
    precision_len = static_cast<int32_t>(precision);
  }
  // 7. Return the string-concatenation of secondsString, the code unit 0x002E
  // (FULL STOP), and fraction.
  seconds_string << "." << fraction_str.substr(0, precision_len);
  return seconds_string.str();
}

const std::string JSTemporal::FormatCalendarAnnotation(
    const std::string& id, ShowCalendar show_calendar) {
  // 1.Assert: showCalendar is "auto", "always", or "never".
  // 2. If showCalendar is "never", return the empty String.
  if (show_calendar == ShowCalendar::kNever) return "";
  // 3. If showCalendar is "auto" and id is "iso8601", return the empty String.
  if (show_calendar == ShowCalendar::kAuto && id == "iso8601") {
    return "";
  }
  // 4. Return the string-concatenation of "[u-ca=", id, and "]".
  std::ostringstream oss;
  oss << "[u-ca=" << id << "]";
  return oss.str();
}

const std::string JSTemporal::PadISOYear(int32_t y) {
  // 1. Assert: y is an integer.
  // 2. If y > 999 and y ≤ 9999, then
  if (y > 999 && y <= 9999) {
    // a. Return y formatted as a four-digit decimal number.
    return std::to_string(y);
  }
  std::ostringstream oss;
  // 3. If y ≥ 0, let yearSign be "+"; otherwise, let yearSign be "-".
  oss << ((y >= 0) ? '+' : '-');
  // 4. Let year be abs(y), formatted as a six-digit decimal number, padded to
  // the left with zeroes as necessary.
  oss << std::setfill('0') << std::setw(6) << std::abs(y);
  // 5. Return the string-concatenation of yearSign and year.
  return oss.str();
}

}  // namespace internal
}  // namespace v8
