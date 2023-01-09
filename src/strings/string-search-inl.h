// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_STRINGS_STRING_SEARCH_INL_H_
#define V8_STRINGS_STRING_SEARCH_INL_H_

#include "src/objects/string-inl.h"
#include "src/strings/string-search.h"

namespace v8 {
namespace internal {

namespace detail {

template <typename PatternChar>
intptr_t SearchCharVectorInConsString(Isolate* isolate, ConsString subject,
                                      base::Vector<const PatternChar> search,
                                      int start_index,
                                      const DisallowGarbageCollection& no_gc) {
  // Prepare string search helpers for searching the char vector in both one-
  // and two-byte strings.
  StringSearch<PatternChar, uint8_t> one_byte_search(isolate, search);
  StringSearch<PatternChar, base::uc16> two_byte_search(isolate, search);

  ConsStringIterator iter(subject, start_index);
  // The offset returned from the first call to iter.Next will be the offset of
  // the start index in the string where the start index starts. We can compare
  // this against the start index itself to get the offset within the ConsString
  // of the first string itself
  int offset;
  String string = iter.Next(&offset);
  int string_offset = start_index - offset;
  DCHECK(!string.is_null());
  while (true) {
    intptr_t index;
    String::FlatContent flat_content = string.GetFlatContent(no_gc);
    DCHECK(flat_content.IsFlat());
    if (flat_content.IsOneByte()) {
      index = one_byte_search.Search(flat_content.ToOneByteVector(), offset);
    } else {
      index = two_byte_search.Search(flat_content.ToUC16Vector(), offset);
    }
    if (index != -1) {
      return string_offset + index;
    }
    string_offset += string.length();
    string = iter.Next(&offset);
    // Subsequent offsets should be zero.
    DCHECK_EQ(offset, 0);

    if (string.is_null()) {
      // We've reached the end of the ConsString, nothing more to search.
      DCHECK_EQ(string_offset, subject.length());
      break;
    }

    // Otherwise, we're not at the end of the ConsString. We might not have
    // found the search string here, but it could be split across this string
    // and the next one in the ConsString. Check whether the N prefix of the
    // search content matches the N suffix of the string.
    for (int len = search.length() - 1; len > 0; --len) {
      bool suffix_matches_prefix;
      if (flat_content.IsOneByte()) {
        suffix_matches_prefix = CompareCharsEqual(
            flat_content.ToOneByteVector().end() - len, search.begin(), len);
      } else {
        suffix_matches_prefix = CompareCharsEqual(
            flat_content.ToUC16Vector().end() - len, search.begin(), len);
      }
      if (suffix_matches_prefix) {
        // Prefix match, bail out.
        return -2;
      }
    }
  }

  return -1;
}

}  // namespace detail

intptr_t SearchFlatStringInConsStringRaw(Isolate* isolate, Address subject,
                                         Address search, int start_index) {
  DisallowGarbageCollection no_gc;
  ConsString subject_str = ConsString::cast(Object(subject));
  String search_str = String::cast(Object(search));
  String::FlatContent search_str_content = search_str.GetFlatContent(no_gc);
  DCHECK(search_str_content.IsFlat());

  if (search_str_content.IsOneByte()) {
    return detail::SearchCharVectorInConsString(
        isolate, subject_str, search_str_content.ToOneByteVector(), start_index,
        no_gc);
  } else {
    return detail::SearchCharVectorInConsString(
        isolate, subject_str, search_str_content.ToUC16Vector(), start_index,
        no_gc);
  }
}

}  // namespace internal
}  // namespace v8

#endif  // V8_STRINGS_STRING_SEARCH_INL_H_
