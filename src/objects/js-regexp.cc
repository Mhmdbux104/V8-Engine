// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-regexp.h"

#include "src/objects/js-array-inl.h"
#include "src/objects/js-regexp-inl.h"

namespace v8 {
namespace internal {

Handle<JSArray> JSRegExpResultIndices::BuildIndicesFromResult(
    Isolate* isolate, Handle<JSRegExpResult> regexp_result) {
  // Create initial empty regexp indices result.
  Handle<Map> regexp_indices_map(Handle<Map>::cast(handle(
      isolate->native_context()->get(Context::REGEXP_RESULT_INDICES_MAP_INDEX),
      isolate)));
  Handle<JSObject> indices =
      isolate->factory()->NewJSObjectFromMap(regexp_indices_map);
  Handle<JSArray> indices_jsarray(Handle<JSArray>::cast(indices));
  Handle<Object> maybe_match_info(regexp_result->match_info(), isolate);
  if (maybe_match_info->IsNullOrUndefined(isolate)) {
    return indices_jsarray;
  }

  // Build indices array from RegExpMatchInfo.
  Handle<RegExpMatchInfo> match_info(
      Handle<RegExpMatchInfo>::cast(maybe_match_info));
  int num_indices = match_info->NumberOfCaptureRegisters();
  int num_results = num_indices >> 1;
  Handle<FixedArray> indices_array =
      isolate->factory()->NewFixedArray(num_results);
  for (int i = 0; i < num_results; i++) {
    int base_index = i * 2;
    int start = match_info->Capture(base_index);
    int end = match_info->Capture(base_index + 1);

    // Any unmatched captures return undefined, otherwise we pack a subarray of
    // the indices.
    if (start == -1) {
      indices_array->set(i, *isolate->factory()->undefined_value());
    } else {
      Handle<FixedArray> indices_sub_array(
          isolate->factory()->NewFixedArray(2));
      indices_sub_array->set(0, Smi::FromInt(start));
      indices_sub_array->set(1, Smi::FromInt(end));
      Handle<JSArray> indices_sub =
          isolate->factory()->NewJSArray(PACKED_ELEMENTS, 0, 0);
      JSArray::SetContent(indices_sub, indices_sub_array);
      indices_array->set(i, *indices_sub);
    }
  }
  JSArray::SetContent(indices_jsarray, indices_array);

  // Build dictionary of group names to indices subarrays.
  FieldIndex groups_index = FieldIndex::ForPropertyIndex(
      indices_jsarray->map(), JSRegExpResultIndices::kGroupsIndex);
  Handle<Object> maybe_names(handle(regexp_result->names(), isolate));
  if (maybe_names->IsNullOrUndefined(isolate)) {
    // If there are no capture groups, make the groups return undefined.
    indices_jsarray->RawFastPropertyAtPut(
        groups_index, *isolate->factory()->undefined_value());
    return indices_jsarray;
  }

  Handle<FixedArray> names(Handle<FixedArray>::cast(maybe_names));
  int num_names = names->length() >> 1;
  Handle<NameDictionary> group_names = NameDictionary::New(isolate, num_names);
  for (int i = 0; i < num_names; i++) {
    int base_offset = i * 2;
    int name_offset = base_offset;
    int index_offset = base_offset + 1;
    Handle<String> name(
        Handle<String>::cast(handle(names->get(name_offset), isolate)));
    Handle<Smi> smi_index(
        Handle<Smi>::cast(handle(names->get(index_offset), isolate)));
    Handle<Object> capture_indices(
        handle(indices_array->get(smi_index->value()), isolate));
    if (!capture_indices->IsNullOrUndefined(isolate)) {
      capture_indices = Handle<JSArray>::cast(capture_indices);
    }
    group_names = NameDictionary::Add(
        isolate, group_names, name, capture_indices, PropertyDetails::Empty());
  }

  // Convert group_names to JSObject and store at groups index of the result
  // indices.
  Handle<FixedArrayBase> elements = isolate->factory()->empty_fixed_array();
  Handle<HeapObject> null =
      Handle<HeapObject>::cast(isolate->factory()->null_value());
  Handle<JSObject> js_group_names =
      isolate->factory()->NewSlowJSObjectWithPropertiesAndElements(
          null, group_names, elements);
  indices_jsarray->RawFastPropertyAtPut(groups_index, *js_group_names);
  return indices_jsarray;
}

}  // namespace internal
}  // namespace v8
