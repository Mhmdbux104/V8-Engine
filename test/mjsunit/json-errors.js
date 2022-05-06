// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function TryParse(s, message) {
  try {
    JSON.parse(s);
    assertUnreachable();
  } catch(e) {
    assertEquals(message, e.message);
  }
}

var s = `{"a\\\\b `;
TryParse(s, "unterminated string");

var s = `{"a\\\\\u03A9 `;
TryParse(s, "unterminated string");

var s = `{"ab `;
TryParse(s, "unterminated string");

var s = `{"a\u03A9 `;
TryParse(s, "unterminated string");

var s = `{"a\nb":"b"}`;
TryParse(s, "\"{\"a\nb\":\"b\"}\" is not valid JSON");

var s = `{"a\nb":"b\u03A9"}`;
TryParse(s, "\"{\"a\nb\":\"b\u03A9\"}\" is not valid JSON");
