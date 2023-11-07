// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-struct.h"

#include "src/objects/lookup-inl.h"
#include "src/objects/map-inl.h"
#include "src/objects/off-heap-hash-table-inl.h"
#include "src/objects/property-descriptor.h"

namespace v8 {
namespace internal {

namespace {

void PrepareMapCommon(Tagged<Map> map) {
  DCHECK(IsAlwaysSharedSpaceJSObjectMap(map));
  DisallowGarbageCollection no_gc;
  // Shared objects have fixed layout ahead of time, so there's no slack.
  map->SetInObjectUnusedPropertyFields(0);
  // Shared objects are not extensible and have a null prototype.
  map->set_is_extensible(false);
  // Shared space objects are not optimizable as prototypes because it is
  // not threadsafe.
  map->set_prototype_validity_cell(Smi::FromInt(Map::kPrototypeChainValid),
                                   kRelaxedStore, SKIP_WRITE_BARRIER);
}

}  // namespace

// static
void AlwaysSharedSpaceJSObject::PrepareMapNoEnumerableProperties(
    Tagged<Map> map) {
  PrepareMapCommon(map);
  map->SetEnumLength(0);
}

// static
void AlwaysSharedSpaceJSObject::PrepareMapNoEnumerableProperties(
    Isolate* isolate, Tagged<Map> map, Tagged<DescriptorArray> descriptors) {
  PrepareMapCommon(map);
  map->InitializeDescriptors(isolate, *descriptors);
  DCHECK_EQ(0, map->NumberOfEnumerableProperties());
  map->SetEnumLength(0);
}

// static
void AlwaysSharedSpaceJSObject::PrepareMapWithEnumerableProperties(
    Isolate* isolate, Handle<Map> map, Handle<DescriptorArray> descriptors,
    int enum_length) {
  PrepareMapCommon(*map);
  // Shared objects with enumerable own properties need to pre-create the enum
  // cache, as creating it lazily is racy.
  map->InitializeDescriptors(isolate, *descriptors);
  FastKeyAccumulator::InitializeFastPropertyEnumCache(
      isolate, map, enum_length, AllocationType::kSharedOld);
  DCHECK_EQ(enum_length, map->EnumLength());
}

// static
Maybe<bool> AlwaysSharedSpaceJSObject::DefineOwnProperty(
    Isolate* isolate, Handle<AlwaysSharedSpaceJSObject> shared_obj,
    Handle<Object> key, PropertyDescriptor* desc,
    Maybe<ShouldThrow> should_throw) {
  // Shared objects are designed to have fixed layout, i.e. their maps are
  // effectively immutable. They are constructed seal, but the semantics of
  // ordinary ECMAScript objects allow writable properties to be upgraded to
  // non-writable properties. This upgrade violates the fixed layout invariant
  // and is disallowed.

  DCHECK(IsName(*key) || IsNumber(*key));  // |key| is a PropertyKey.
  PropertyKey lookup_key(isolate, key);
  LookupIterator it(isolate, shared_obj, lookup_key, LookupIterator::OWN);
  PropertyDescriptor current;
  MAYBE_RETURN(GetOwnPropertyDescriptor(&it, &current), Nothing<bool>());

  // The only redefinition allowed is to set the value if all attributes match.
  if (!it.IsFound() ||
      PropertyDescriptor::IsDataDescriptor(desc) !=
          PropertyDescriptor::IsDataDescriptor(&current) ||
      desc->ToAttributes() != current.ToAttributes()) {
    DCHECK(!shared_obj->map()->is_extensible());
    RETURN_FAILURE(isolate, GetShouldThrow(isolate, should_throw),
                   NewTypeError(MessageTemplate::kDefineDisallowedFixedLayout,
                                it.GetName()));
  }
  DCHECK(it.property_attributes() == desc->ToAttributes());
  if (desc->has_value()) {
    return Object::SetDataProperty(&it, desc->value());
  }
  return Just(true);
}

Maybe<bool> AlwaysSharedSpaceJSObject::HasInstance(
    Isolate* isolate, Handle<JSFunction> constructor, Handle<Object> object) {
  if (!constructor->has_prototype_slot() || !constructor->has_initial_map() ||
      !IsJSReceiver(*object)) {
    return Just(false);
  }
  Handle<Map> constructor_map = handle(constructor->initial_map(), isolate);
  PrototypeIterator iter(isolate, Handle<JSReceiver>::cast(object),
                         kStartAtReceiver);
  Handle<Map> current_map;
  while (true) {
    current_map = handle(PrototypeIterator::GetCurrent(iter)->map(), isolate);
    if (current_map.is_identical_to(constructor_map)) {
      return Just(true);
    }
    if (!iter.AdvanceFollowingProxies()) return Nothing<bool>();
    if (iter.IsAtEnd()) return Just(false);
  }
}

// Hash table mapping string keys to shared struct maps.
class SharedStructTypeRegistry::Data : public OffHeapHashTableBase<Data> {
 public:
  static constexpr int kEntrySize = 2;
  static constexpr int kEntryValueIndex = 1;
  static constexpr int kMaxEmptyFactor = 4;
  static constexpr int kMinCapacity = 4;

  explicit Data(int capacity) : OffHeapHashTableBase<Data>(capacity) {}

  static uint32_t Hash(Tagged<Object> key) { return String::cast(key)->hash(); }

  template <typename IsolateT>
  static bool KeyIsMatch(IsolateT* isolate, Handle<String> key,
                         Tagged<Object> obj) {
    auto string = Tagged<String>::cast(obj);
    DCHECK(IsInternalizedString(*key));
    DCHECK(IsInternalizedString(*string));
    return *key == *string;
  }

  Tagged<Object> GetKey(PtrComprCageBase cage_base, InternalIndex index) const {
    return slot(index).load(cage_base);
  }
  Tagged<Map> GetMap(PtrComprCageBase cage_base, InternalIndex index) const {
    return Tagged<Map>::cast(slot(index, kEntryValueIndex).load(cage_base));
  }

  void SetKey(InternalIndex index, Tagged<Object> key) {
    DCHECK(IsInternalizedString(key));
    slot(index).store(key);
  }
  void Set(InternalIndex index, Tagged<String> key, Tagged<Map> map) {
    SetKey(index, key);
    slot(index, kEntryValueIndex).store(map);
  }

  void CopyEntryExcludingKeyInto(PtrComprCageBase cage_base,
                                 InternalIndex from_index, Data* to,
                                 InternalIndex to_index) {
    Tagged<Object> v = slot(from_index, kEntryValueIndex).load(cage_base);
    to->slot(to_index, kEntryValueIndex).store(v);
  }

  static std::unique_ptr<Data> New(int capacity) {
    return std::unique_ptr<Data>(new (capacity) Data(capacity));
  }

  void* operator new(size_t size, int capacity) {
    DCHECK_GE(capacity, kMinCapacity);
    DCHECK_EQ(size, sizeof(Data));
    return OffHeapHashTableBase<Data>::Allocate<Data,
                                                offsetof(Data, elements_)>(
        capacity);
  }
  void* operator new(size_t size) = delete;

  void operator delete(void* table) { OffHeapHashTableBase<Data>::Free(table); }
};

SharedStructTypeRegistry::SharedStructTypeRegistry()
    : data_(Data::New(Data::kMinCapacity)) {}

SharedStructTypeRegistry::~SharedStructTypeRegistry() = default;

// static
Handle<Map> JSSharedStruct::CreateInstanceMap(
    Isolate* isolate, const std::vector<Handle<Name>>& field_names,
    const std::set<uint32_t>& element_names) {
  auto* factory = isolate->factory();

  int num_fields = 0;
  int num_elements = 0;

  // Create the DescriptorArray if there are fields or elements.
  Handle<DescriptorArray> descriptors;
  if (!field_names.empty() || !element_names.empty()) {
    const int extra_descriptor_for_elements_template =
        element_names.empty() ? 0 : 1;
    descriptors = factory->NewDescriptorArray(
        static_cast<int>(field_names.size() +
                         extra_descriptor_for_elements_template),
        0, AllocationType::kSharedOld);

    for (const Handle<Name>& field_name : field_names) {
      // Shared structs' fields need to be aligned, so make it all tagged.
      PropertyDetails details(
          PropertyKind::kData, SEALED, PropertyLocation::kField,
          PropertyConstness::kMutable, Representation::Tagged(), num_fields);
      descriptors->Set(InternalIndex(num_fields), *field_name,
                       MaybeObject::FromObject(FieldType::Any()), details);
      num_fields++;
    }

    // Elements in shared structs are only supported as a dictionary. Create the
    // template NumberDictionary if needed.
    Handle<NumberDictionary> elements_template;
    if (!element_names.empty()) {
      num_elements = static_cast<int>(element_names.size());
      elements_template = NumberDictionary::New(isolate, num_elements,
                                                AllocationType::kSharedOld);
      for (uint32_t index : element_names) {
        PropertyDetails details(PropertyKind::kData, SEALED,
                                PropertyConstness::kMutable, 0);
        NumberDictionary::UncheckedAdd<Isolate, AllocationType::kSharedOld>(
            isolate, elements_template, index,
            ReadOnlyRoots(isolate).undefined_value_handle(), details);
      }
      elements_template->SetInitialNumberOfElements(num_elements);
      DCHECK(elements_template->InAnySharedSpace());

      // Abuse the class fields private symbol to store the elements template
      // on shared struct constructors.
      // TODO(v8:12547): Find a better symbol?
      Descriptor d =
          Descriptor::DataConstant(factory->class_fields_symbol(),
                                   elements_template, ALL_ATTRIBUTES_MASK);
      descriptors->Set(InternalIndex(num_fields), &d);
    }

    descriptors->Sort();
  }

  // Calculate the size for instances and create the map.
  int instance_size;
  int in_object_properties;
  JSFunction::CalculateInstanceSizeHelper(JS_SHARED_STRUCT_TYPE, false, 0,
                                          num_fields, &instance_size,
                                          &in_object_properties);
  Handle<Map> instance_map =
      factory->NewMap(JS_SHARED_STRUCT_TYPE, instance_size, DICTIONARY_ELEMENTS,
                      in_object_properties, AllocationType::kSharedMap);

  // Prepare the enum cache if necessary.
  if (num_fields == 0 && num_elements == 0) {
    // No properties at all.
    AlwaysSharedSpaceJSObject::PrepareMapNoEnumerableProperties(*instance_map);
  } else if (num_fields == 0 && num_elements != 0) {
    // Have elements, but no non-element fields.
    AlwaysSharedSpaceJSObject::PrepareMapNoEnumerableProperties(
        isolate, *instance_map, *descriptors);
  } else {
    // Have non-element fields.
    AlwaysSharedSpaceJSObject::PrepareMapWithEnumerableProperties(
        isolate, instance_map, descriptors, num_fields);
  }

  // Structs have fixed layout ahead of time, so there's no slack.
  int out_of_object_properties = num_fields - in_object_properties;
  if (out_of_object_properties != 0) {
    instance_map->SetOutOfObjectUnusedPropertyFields(0);
  }

  return instance_map;
}

// static
MaybeHandle<NumberDictionary> JSSharedStruct::GetElementsTemplate(
    Isolate* isolate, Handle<Map> instance_map) {
  DCHECK(IsJSSharedStructMap(*instance_map));
  Handle<DescriptorArray> descriptors(instance_map->instance_descriptors(),
                                      isolate);
  InternalIndex elements_template_index = descriptors->Search(
      ReadOnlyRoots(isolate).class_fields_symbol(), *instance_map);
  MaybeHandle<NumberDictionary> elements_template;
  if (elements_template_index.is_found()) {
    DCHECK_EQ(PropertyLocation::kDescriptor,
              descriptors->GetDetails(elements_template_index).location());
    elements_template =
        handle(NumberDictionary::cast(descriptors->GetStrongValue(
                   isolate, elements_template_index)),
               isolate);
  }
  return elements_template;
}

// static
bool JSSharedStruct::IsElementsTemplateDescriptor(Isolate* isolate,
                                                  Tagged<Map> instance_map,
                                                  InternalIndex i) {
  DCHECK(IsJSSharedStructMap(instance_map));
  return instance_map->instance_descriptors(isolate)->GetKey(i) ==
         ReadOnlyRoots(isolate).class_fields_symbol();
}

MaybeHandle<Map> SharedStructTypeRegistry::Register(
    Isolate* isolate, Handle<String> key,
    const std::vector<Handle<Name>>& field_names,
    const std::set<uint32_t>& element_names) {
#define THROW_REGISTRY_MISMATCH_ERROR(isolate, key)                          \
  THROW_NEW_ERROR(                                                           \
      isolate,                                                               \
      NewTypeError(MessageTemplate::kSharedStructTypeRegistryMismatch, key), \
      Map)

  key = isolate->factory()->InternalizeString(key);

  base::MutexGuard data_guard(&data_mutex_);

  InternalIndex entry = data_->FindEntry(isolate, key, key->hash());
  if (entry.is_not_found()) {
    // The entry is empty, so create a new instance map as the canonical one.
    EnsureCapacity(isolate, 1);
    entry = data_->FindInsertionEntry(isolate, key->hash());
    Handle<Map> map =
        JSSharedStruct::CreateInstanceMap(isolate, field_names, element_names);
    data_->AddAt(isolate, entry, *key, *map);
    return map;
  }

  // There is an existing map, which is considered a match iff all of the
  // following hold:
  // - field names are the same element-wise (in order)
  // - element indices are the same
  const int extra_descriptor_for_elements_template =
      element_names.empty() ? 0 : 1;
  int num_fields = static_cast<int>(field_names.size());
  Handle<Map> existing_map = handle(data_->GetMap(isolate, entry), isolate);
  // There is one descriptor for each field, and an elements template, if there
  // are any elements.
  if (num_fields + extra_descriptor_for_elements_template !=
      existing_map->NumberOfOwnDescriptors()) {
    THROW_REGISTRY_MISMATCH_ERROR(isolate, key);
  }

  Tagged<DescriptorArray> existing_descriptors =
      existing_map->instance_descriptors(isolate);
  auto field_names_iter = field_names.begin();
  for (InternalIndex i : existing_map->IterateOwnDescriptors()) {
    Tagged<Name> existing_name = existing_descriptors->GetKey(i);
    DCHECK(IsUniqueName(existing_name));
    if (existing_name == ReadOnlyRoots(isolate).class_fields_symbol()) {
      // The elements template is checked later.
      continue;
    }
    Tagged<Name> name = **field_names_iter;
    DCHECK(IsUniqueName(name));
    if (name != existing_name) {
      THROW_REGISTRY_MISMATCH_ERROR(isolate, key);
    }
    ++field_names_iter;
  }

  Handle<NumberDictionary> elements_template;
  if (JSSharedStruct::GetElementsTemplate(isolate, existing_map)
          .ToHandle(&elements_template)) {
    if (static_cast<int>(element_names.size()) !=
        elements_template->NumberOfElements()) {
      THROW_REGISTRY_MISMATCH_ERROR(isolate, key);
    }
    for (int element : element_names) {
      if (elements_template->FindEntry(isolate, element).is_not_found()) {
        THROW_REGISTRY_MISMATCH_ERROR(isolate, key);
      }
    }
  }

  return existing_map;

#undef THROW_REGISTRY_MISMATCH_ERROR
}

void SharedStructTypeRegistry::IterateElements(Isolate* isolate,
                                               RootVisitor* visitor) {
  // This should only happen during a global safepoint, when all workers and
  // background threads are paused, so no need to take the data mutex.
  isolate->global_safepoint()->AssertActive();
  data_->IterateElements(Root::kSharedStructTypeRegistry, visitor);
}

void SharedStructTypeRegistry::EnsureCapacity(PtrComprCageBase cage_base,
                                              int additional_elements) {
  data_mutex_.AssertHeld();

  int new_capacity;
  if (data_->ShouldResizeToAdd(additional_elements, &new_capacity)) {
    std::unique_ptr<Data> new_data(Data::New(new_capacity));
    data_->RehashInto(cage_base, new_data.get());
    data_ = std::move(new_data);
  }
}

}  // namespace internal
}  // namespace v8
