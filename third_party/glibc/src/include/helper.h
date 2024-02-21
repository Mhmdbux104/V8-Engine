// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef HELPER_H
#define HELPER_H

#ifndef __has_builtin
#define __has_builtin(x) 0
#endif

#ifndef __has_attribute
#define __has_attribute(x) 0
#endif

#ifndef __glibc_unlikely
#if defined(__GNUC__) || __has_builtin(__builtin_expect)
#define __glibc_unlikely(condition) (__builtin_expect(!!(condition), 0))
#else
#define __glibc_unlikely(condition) (condition) /* NOT SUPPORTED */
#endif
#endif

#ifndef NOINLINE
#if defined(__GNUC__) || __has_attribute(noinline)
#define NOINLINE __attribute__((noinline))
#else
#define NOINLINE /* NOT SUPPORTED */
#endif
#endif

#endif  // HELPER_H
