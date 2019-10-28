// Copyright 2019 The Chromium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_CRDTP_EXPORT_H_
#define V8_CRDTP_EXPORT_H_

#if defined(COMPONENT_BUILD)
#if defined(WIN32)

#if defined(V8_CRDTP_IMPLEMENTATION)
#define V8_CRDTP_EXPORT __declspec(dllexport)
#else
#define V8_CRDTP_EXPORT __declspec(dllimport)
#endif  // defined(V8_CRDTP_IMPLEMENTATION)

#else  // defined(WIN32)
#if defined(V8_CRDTP_IMPLEMENTATION)
#define V8_CRDTP_EXPORT __attribute__((visibility("default")))
#else
#define V8_CRDTP_EXPORT
#endif
#endif

#else  // defined(COMPONENT_BUILD)
#define V8_CRDTP_EXPORT
#endif

#endif  // V8_CRDTP_EXPORT_H_
