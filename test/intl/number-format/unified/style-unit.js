// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-numberformat-unified

// Test defalt

let nf = new Intl.NumberFormat();
assertEquals(undefined, nf.resolvedOptions().unit);

nf = new Intl.NumberFormat("en");
assertEquals(undefined, nf.resolvedOptions().unit);

nf = new Intl.NumberFormat("en", {style: 'decimal'});
assertEquals(undefined, nf.resolvedOptions().unit);

nf = new Intl.NumberFormat("en", {style: 'currency', currency: 'TWD'});
assertEquals(undefined, nf.resolvedOptions().unit);

nf = new Intl.NumberFormat("en", {style: 'percent'});
assertEquals('percent', nf.resolvedOptions().unit);

assertThrows(() => new Intl.NumberFormat("en", {style: 'unit'}), TypeError);

const validUnits = [
  'acre-foot',
  'acre',
  'ampere',
  'arc-minute',
  'arc-second',
  'astronomical-unit',
  'bit',
  'bushel',
  'byte',
  'calorie',
  'carat',
  'celsius',
  'centiliter',
  'centimeter',
  'century',
  'cubic-centimeter',
  'cubic-foot',
  'cubic-inch',
  'cubic-kilometer',
  'cubic-meter',
  'cubic-mile',
  'cubic-yard',
  'cup-metric',
  'cup',
  // 'day-person',  // due to ICU-20332
  'day',
  'deciliter',
  'decimeter',
  'degree',
  'fahrenheit',
  'fathom',
  'fluid-ounce',
  'foodcalorie',
  'foot',
  'furlong',
  'g-force',
  'gallon-imperial',
  'gallon',
  'generic',
  'gigabit',
  'gigabyte',
  'gigahertz',
  'gigawatt',
  'gram',
  'hectare',
  'hectoliter',
  'hectopascal',
  'hertz',
  'horsepower',
  'hour',
  'inch-hg',
  'inch',
  'joule',
  'karat',
  'kelvin',
  'kilobit',
  'kilobyte',
  'kilocalorie',
  'kilogram',
  'kilohertz',
  'kilojoule',
  'kilometer-per-hour',
  'kilometer',
  'kilowatt-hour',
  'kilowatt',
  'knot',
  'light-year',
  'liter-per-100kilometers',
  'liter-per-kilometer',
  'liter',
  'lux',
  'megabit',
  'megabyte',
  'megahertz',
  'megaliter',
  'megawatt',
  'meter-per-second-squared',
  'meter-per-second',
  'meter',
  'metric-ton',
  'microgram',
  'micrometer',
  'microsecond',
  'mile-per-gallon-imperial',
  'mile-per-gallon',
  'mile-per-hour',
  'mile-scandinavian',
  'mile',
  'milliampere',
  'millibar',
  'milligram-per-deciliter',
  'milligram',
  'milliliter',
  'millimeter-of-mercury',
  'millimeter',
  'millimole-per-liter',
  'millisecond',
  'milliwatt',
  'minute',
  // 'month-person',  // due to ICU-20332
  'month',
  'nanometer',
  'nanosecond',
  'nautical-mile',
  'ohm',
  'ounce-troy',
  'ounce',
  'parsec',
  'part-per-million',
  'picometer',
  'pint-metric',
  'pint',
  'pound-per-square-inch',
  'pound',
  'quart',
  'radian',
  'revolution',
  'second',
  'square-centimeter',
  'square-foot',
  'square-inch',
  'square-kilometer',
  'square-meter',
  'square-mile',
  'square-yard',
  'stone',
  'tablespoon',
  'teaspoon',
  'terabit',
  'terabyte',
  'ton',
  'volt',
  'watt',
  // 'week-person',  // due to ICU-20332
  'week',
  'yard',
  // 'year-person',  // due to ICU-20332
  'year',
];

for (const unit of validUnits) {
  let resolved = new Intl.NumberFormat("en", {style: 'unit', unit}).resolvedOptions();
  assertEquals('unit', resolved.style);
  assertEquals(unit, resolved.unit);
}
