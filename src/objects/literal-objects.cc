// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/literal-objects.h"

#include "src/factory.h"
#include "src/isolate.h"
#include "src/objects-inl.h"
#include "src/property-descriptor.h"

namespace v8 {
namespace internal {

Object* BoilerplateDescription::name(int index) const {
  // get() already checks for out of bounds access, but we do not want to allow
  // access to the last element, if it is the number of properties.
  DCHECK_NE(size(), index);
  return get(2 * index);
}

Object* BoilerplateDescription::value(int index) const {
  return get(2 * index + 1);
}

int BoilerplateDescription::size() const {
  DCHECK_EQ(0, (length() - (this->has_number_of_properties() ? 1 : 0)) % 2);
  // Rounding is intended.
  return length() / 2;
}

int BoilerplateDescription::backing_store_size() const {
  if (has_number_of_properties()) {
    // If present, the last entry contains the number of properties.
    return Smi::ToInt(this->get(length() - 1));
  }
  // If the number is not given explicitly, we assume there are no
  // properties with computed names.
  return size();
}

void BoilerplateDescription::set_backing_store_size(Isolate* isolate,
                                                    int backing_store_size) {
  DCHECK(has_number_of_properties());
  DCHECK_NE(size(), backing_store_size);
  Handle<Object> backing_store_size_obj =
      isolate->factory()->NewNumberFromInt(backing_store_size);
  set(length() - 1, *backing_store_size_obj);
}

bool BoilerplateDescription::has_number_of_properties() const {
  return length() % 2 != 0;
}

bool TemplateObjectDescription::Equals(
    TemplateObjectDescription const* that) const {
  if (this->raw_strings()->length() == that->raw_strings()->length()) {
    for (int i = this->raw_strings()->length(); --i >= 0;) {
      if (this->raw_strings()->get(i) != that->raw_strings()->get(i)) {
        return false;
      }
    }
    return true;
  }
  return false;
}

// static
Handle<JSArray> TemplateObjectDescription::GetTemplateObject(
    Handle<TemplateObjectDescription> description,
    Handle<Context> native_context) {
  DCHECK(native_context->IsNativeContext());
  Isolate* const isolate = native_context->GetIsolate();
  Handle<ArrayList> template_object_list(native_context->template_object_list(),
                                         isolate);
  DCHECK_EQ(0, template_object_list->Length() % 2);

  // TODO(bmeurer): Use a proper hash table.
  for (int i = 0; i < template_object_list->Length(); i += 2) {
    if (TemplateObjectDescription::cast(template_object_list->Get(i))
            ->Equals(*description)) {
      return handle(JSArray::cast(template_object_list->Get(i + 1)), isolate);
    }
  }

  // Create the raw object from the {raw_strings}.
  Handle<FixedArray> raw_strings(description->raw_strings(), isolate);
  Handle<JSArray> raw_object = isolate->factory()->NewJSArrayWithElements(
      raw_strings, PACKED_ELEMENTS, raw_strings->length(), TENURED);

  // Create the template object from the {cooked_strings}.
  Handle<FixedArray> cooked_strings(description->cooked_strings(), isolate);
  Handle<JSArray> template_object = isolate->factory()->NewJSArrayWithElements(
      cooked_strings, PACKED_ELEMENTS, cooked_strings->length(), TENURED);

  // Freeze the {raw_object}.
  JSObject::SetIntegrityLevel(raw_object, FROZEN, Object::THROW_ON_ERROR)
      .ToChecked();

  // Install a "raw" data property for {raw_object} on {template_object}.
  PropertyDescriptor raw_desc;
  raw_desc.set_value(raw_object);
  raw_desc.set_configurable(false);
  raw_desc.set_enumerable(false);
  raw_desc.set_writable(false);
  JSArray::DefineOwnProperty(isolate, template_object,
                             isolate->factory()->raw_string(), &raw_desc,
                             Object::THROW_ON_ERROR)
      .ToChecked();

  // Freeze the {template_object} as well.
  JSObject::SetIntegrityLevel(template_object, FROZEN, Object::THROW_ON_ERROR)
      .ToChecked();

  // Remember the {template_object} in the {template_object_list}.
  template_object_list = ArrayList::Add(template_object_list, description);
  template_object_list = ArrayList::Add(template_object_list, template_object);
  native_context->set_template_object_list(*template_object_list);

  return template_object;
}

}  // namespace internal
}  // namespace v8
