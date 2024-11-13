// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-temporal

const locales = [
    "en-US",
    "de-DE",
    "zh-CN",
];

for (const locale of locales) {
    const duration = {
        days: 1,
        hours: 6,
        minutes: 30,
    };
    assertEquals(Temporal.Duration.from(duration).toLocaleString(locale),
        (new Intl.DurationFormat(locale)).format(duration));
}
