// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-externalize-string
let str1 = "external string turned into two byte";
let str2 = str1.substring(1);
externalizeString(str1, true);
assertEquals(
  ["x", "t", "e", "r", "n", "a", "l", " ",
  "s", "t", "r", "i", "n", "g", " ",
  "t", "u", "r", "n", "e", "d", " ",
  "i", "n", "t", "o", " ",
  "t", "w", "o", " ",
  "b", "y", "t", "e"], str2.split(""));
