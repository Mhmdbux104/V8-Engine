// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_WEAK_REFS_H_
#define V8_OBJECTS_JS_WEAK_REFS_H_

#include "src/objects/js-objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

// FIXME: add comment
class JSWeakFactory : public JSObject {
 public:
  // TODO(marja): maybe change to JSFunction if the spec changes to detect the
  // error earlier.
  // FIXME: maybe JSObject?
  DECL_ACCESSORS(cleanup, Object)

  DECL_ACCESSORS(cells, Object)
  DECL_ACCESSORS(cleared_cells, Object)

  DECL_PRINTER(JSWeakFactory)
  DECL_VERIFIER(JSWeakFactory)

  DECL_CAST(JSWeakFactory)

  inline static void ScheduleCleanupTask(Handle<JSWeakFactory> factory,
                                         Isolate* isolate);

  static const int kCleanupOffset = JSObject::kHeaderSize;
  static const int kCellsOffset = kCleanupOffset + kPointerSize;
  static const int kClearedCellsOffset = kCellsOffset + kPointerSize;
  static const int kSize = kClearedCellsOffset + kPointerSize;

 private:
  class CleanupTask : public v8::Task {
   public:
    inline CleanupTask(Isolate* isolate, Handle<JSObject> factory,
                       Handle<Context> native_context);
    void Run() override;

   private:
    v8::Persistent<v8::Object> factory_;
    v8::Persistent<v8::Context> native_context_;
    Isolate* isolate_;
  };

  DISALLOW_IMPLICIT_CONSTRUCTORS(JSWeakFactory);
};

// FIXME: add comment
class JSWeakCell : public JSObject {
 public:
  DECL_PRINTER(JSWeakCell)
  DECL_VERIFIER(JSWeakCell)

  DECL_ACCESSORS(factory, JSWeakFactory)
  DECL_ACCESSORS(object, Object)

  DECL_CAST(JSWeakCell)

  DECL_ACCESSORS(prev, Object)
  DECL_ACCESSORS(next, Object)

  static const int kFactoryOffset = JSObject::kHeaderSize;
  static const int kObjectOffset = kFactoryOffset + kPointerSize;
  static const int kPrevOffset = kObjectOffset + kPointerSize;
  static const int kNextOffset = kPrevOffset + kPointerSize;
  static const int kSize = kNextOffset + kPointerSize;

  class BodyDescriptor;

  static inline void NullifyAndScheduleCleanupTaskIfNeeded(
      Handle<JSWeakCell> cell, Isolate* isolate);

  DISALLOW_IMPLICIT_CONSTRUCTORS(JSWeakCell);
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_WEAK_REFS_H_
