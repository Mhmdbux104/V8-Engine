// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(function(globalObject) {

  let globalIgnore = new Set([
      'arguments',
      'console',
      'load',
      'os',
      'performance',
      'print',
      'printErr',
      'quit',
      'read',
      'readbuffer',
      'readline',
      'Realm',
      'setTimeout',
      'testRunner',
      'version',
      'WebAssembly',
      'Worker',
      'write',
  ]);

  let functionIgnore = new Set([
      'arguments',
      'caller',
      'length',
      'name',
  ]);

  let wellKnownSymbols = new Map([
    [Symbol.hasInstance, '@@hasInstance'],
    [Symbol.isConcatSpreadable, '@@isConcatSpreadable'],
    [Symbol.iterator, '@@iterator'],
    [Symbol.match, '@@match'],
    [Symbol.replace, '@@replace'],
    [Symbol.search, '@@search'],
    [Symbol.species, '@@species'],
    [Symbol.split, '@@split'],
    [Symbol.toPrimitive, '@@toPrimitive'],
    [Symbol.toStringTag, '@@toStringTag'],
    [Symbol.unscopables, '@@unscopables'],
  ]);

  function enqueue(o, dest) {
    objects.add(o);
    queue.push({o, dest});
  }

  let objects = new Set();
  let root = new Map();
  let queue = [];
  enqueue(globalObject, root);

  while (queue.length > 0) {
    let {o, dest} = queue.shift();
    let names = Object.getOwnPropertyNames(o);
    let filter = name => true;

    if (o === globalObject) {
      filter = name => !globalIgnore.has(name);
    } else if (typeof o === 'function') {
      filter = name => !functionIgnore.has(name);
    }

    let symbols = Object.getOwnPropertySymbols(o);
    for (let symbol of symbols) {
      let name = wellKnownSymbols.get(symbol);
      dest.set(name, {type: typeof symbol, value: null});
    }

    for (let name of names.filter(filter).sort()) {
      let descriptor = Object.getOwnPropertyDescriptor(o, name);
      let type, value;
      if ('value' in descriptor) {
        value = descriptor.value;
        type = typeof value;
      } else if ('get' in descriptor || 'set' in descriptor) {
        type = 'property';
      } else {
        type = typeof o[value];
      }

      let child = null;

      if ((type === 'object' || type === 'function') && !(objects.has(value))) {
        child = new Map();
        enqueue(value, child);
      }

      dest.set(name, {type, value: child});
    }
  }

  let result = '';
  function output(s) {
    result += s + '\n';
  }

  function outputObject(o, indent) {
    let names = [...o.keys()].sort();
    for (let name of names) {
      let {type, value} = o.get(name);
      output(`${indent}${type} ${name}`);
      if (value) {
        outputObject(value, indent + '  ');
      }
    }
  }

  outputObject(root, '');

  let expected = `
symbol @@toStringTag
function Array
  symbol @@species
  function from
  function isArray
  function of
  object prototype
    symbol @@iterator
    symbol @@unscopables
    function concat
    function constructor
    function copyWithin
    function entries
    function every
    function fill
    function filter
    function find
    function findIndex
    function forEach
    function includes
    function indexOf
    function join
    function keys
    function lastIndexOf
    number length
    function map
    function pop
    function push
    function reduce
    function reduceRight
    function reverse
    function shift
    function slice
    function some
    function sort
    function splice
    function toLocaleString
    function toString
    function unshift
function ArrayBuffer
  symbol @@species
  function isView
  object prototype
    symbol @@toStringTag
    property byteLength
    function constructor
    function slice
object Atomics
  symbol @@toStringTag
  function add
  function and
  function compareExchange
  function exchange
  function isLockFree
  function load
  function or
  function store
  function sub
  function wait
  function wake
  function xor
function Boolean
  object prototype
    function constructor
    function toString
    function valueOf
function DataView
  object prototype
    symbol @@toStringTag
    property buffer
    property byteLength
    property byteOffset
    function constructor
    function getFloat32
    function getFloat64
    function getInt16
    function getInt32
    function getInt8
    function getUint16
    function getUint32
    function getUint8
    function setFloat32
    function setFloat64
    function setInt16
    function setInt32
    function setInt8
    function setUint16
    function setUint32
    function setUint8
function Date
  function UTC
  function now
  function parse
  object prototype
    symbol @@toPrimitive
    function constructor
    function getDate
    function getDay
    function getFullYear
    function getHours
    function getMilliseconds
    function getMinutes
    function getMonth
    function getSeconds
    function getTime
    function getTimezoneOffset
    function getUTCDate
    function getUTCDay
    function getUTCFullYear
    function getUTCHours
    function getUTCMilliseconds
    function getUTCMinutes
    function getUTCMonth
    function getUTCSeconds
    function getYear
    function setDate
    function setFullYear
    function setHours
    function setMilliseconds
    function setMinutes
    function setMonth
    function setSeconds
    function setTime
    function setUTCDate
    function setUTCFullYear
    function setUTCHours
    function setUTCMilliseconds
    function setUTCMinutes
    function setUTCMonth
    function setUTCSeconds
    function setYear
    function toDateString
    function toGMTString
    function toISOString
    function toJSON
    function toLocaleDateString
    function toLocaleString
    function toLocaleTimeString
    function toString
    function toTimeString
    function toUTCString
    function valueOf
function Error
  function captureStackTrace
  object prototype
    function constructor
    string message
    string name
    function toString
  number stackTraceLimit
function EvalError
  object prototype
    function constructor
    string message
    string name
    function toString
function Float32Array
  number BYTES_PER_ELEMENT
  object prototype
    number BYTES_PER_ELEMENT
    function constructor
function Float64Array
  number BYTES_PER_ELEMENT
  object prototype
    number BYTES_PER_ELEMENT
    function constructor
function Function
  function prototype
    symbol @@hasInstance
    function apply
    function bind
    function call
    function constructor
    function toString
number Infinity
function Int16Array
  number BYTES_PER_ELEMENT
  object prototype
    number BYTES_PER_ELEMENT
    function constructor
function Int32Array
  number BYTES_PER_ELEMENT
  object prototype
    number BYTES_PER_ELEMENT
    function constructor
function Int8Array
  number BYTES_PER_ELEMENT
  object prototype
    number BYTES_PER_ELEMENT
    function constructor
object Intl
  function Collator
    object prototype
      symbol @@toStringTag
      property compare
      function constructor
      function resolvedOptions
    function supportedLocalesOf
  function DateTimeFormat
    object prototype
      symbol @@toStringTag
      function constructor
      property format
      function formatToParts
      function resolvedOptions
    function supportedLocalesOf
  function NumberFormat
    object prototype
      symbol @@toStringTag
      function constructor
      property format
      function formatToParts
      function resolvedOptions
    function supportedLocalesOf
  function PluralRules
    object prototype
      symbol @@toStringTag
      function constructor
      function resolvedOptions
      function select
    function supportedLocalesOf
  function getCanonicalLocales
  function v8BreakIterator
    object prototype
      symbol @@toStringTag
      property adoptText
      property breakType
      function constructor
      property current
      property first
      property next
      function resolvedOptions
    function supportedLocalesOf
object JSON
  symbol @@toStringTag
  function parse
  function stringify
function Map
  symbol @@species
  object prototype
    symbol @@iterator
    symbol @@toStringTag
    function clear
    function constructor
    function delete
    function entries
    function forEach
    function get
    function has
    function keys
    function set
    property size
    function values
object Math
  symbol @@toStringTag
  number E
  number LN10
  number LN2
  number LOG10E
  number LOG2E
  number PI
  number SQRT1_2
  number SQRT2
  function abs
  function acos
  function acosh
  function asin
  function asinh
  function atan
  function atan2
  function atanh
  function cbrt
  function ceil
  function clz32
  function cos
  function cosh
  function exp
  function expm1
  function floor
  function fround
  function hypot
  function imul
  function log
  function log10
  function log1p
  function log2
  function max
  function min
  function pow
  function random
  function round
  function sign
  function sin
  function sinh
  function sqrt
  function tan
  function tanh
  function trunc
number NaN
function Number
  number EPSILON
  number MAX_SAFE_INTEGER
  number MAX_VALUE
  number MIN_SAFE_INTEGER
  number MIN_VALUE
  number NEGATIVE_INFINITY
  number NaN
  number POSITIVE_INFINITY
  function isFinite
  function isInteger
  function isNaN
  function isSafeInteger
  function parseFloat
  function parseInt
  object prototype
    function constructor
    function toExponential
    function toFixed
    function toLocaleString
    function toPrecision
    function toString
    function valueOf
function Object
  function assign
  function create
  function defineProperties
  function defineProperty
  function entries
  function freeze
  function getOwnPropertyDescriptor
  function getOwnPropertyDescriptors
  function getOwnPropertyNames
  function getOwnPropertySymbols
  function getPrototypeOf
  function is
  function isExtensible
  function isFrozen
  function isSealed
  function keys
  function preventExtensions
  object prototype
    function __defineGetter__
    function __defineSetter__
    function __lookupGetter__
    function __lookupSetter__
    property __proto__
    function constructor
    function hasOwnProperty
    function isPrototypeOf
    function propertyIsEnumerable
    function toLocaleString
    function toString
    function valueOf
  function seal
  function setPrototypeOf
  function values
function Promise
  symbol @@species
  function all
  object prototype
    symbol @@toStringTag
    function catch
    function constructor
    function finally
    function then
  function race
  function reject
  function resolve
function Proxy
  function revocable
function RangeError
  object prototype
    function constructor
    string message
    string name
    function toString
function ReferenceError
  object prototype
    function constructor
    string message
    string name
    function toString
object Reflect
  function apply
  function construct
  function defineProperty
  function deleteProperty
  function get
  function getOwnPropertyDescriptor
  function getPrototypeOf
  function has
  function isExtensible
  function ownKeys
  function preventExtensions
  function set
  function setPrototypeOf
function RegExp
  property $&
  property $'
  property $+
  property $1
  property $2
  property $3
  property $4
  property $5
  property $6
  property $7
  property $8
  property $9
  property $_
  property $\`
  symbol @@species
  property input
  property lastMatch
  property lastParen
  property leftContext
  object prototype
    symbol @@match
    symbol @@replace
    symbol @@search
    symbol @@split
    function compile
    function constructor
    property dotAll
    function exec
    property flags
    property global
    property ignoreCase
    property multiline
    property source
    property sticky
    function test
    function toString
    property unicode
  property rightContext
function Set
  symbol @@species
  object prototype
    symbol @@iterator
    symbol @@toStringTag
    function add
    function clear
    function constructor
    function delete
    function entries
    function forEach
    function has
    function keys
    property size
    function values
function SharedArrayBuffer
  symbol @@species
  object prototype
    symbol @@toStringTag
    property byteLength
    function constructor
    function slice
function String
  function fromCharCode
  function fromCodePoint
  object prototype
    symbol @@iterator
    function anchor
    function big
    function blink
    function bold
    function charAt
    function charCodeAt
    function codePointAt
    function concat
    function constructor
    function endsWith
    function fixed
    function fontcolor
    function fontsize
    function includes
    function indexOf
    function italics
    function lastIndexOf
    number length
    function link
    function localeCompare
    function match
    function normalize
    function padEnd
    function padStart
    function repeat
    function replace
    function search
    function slice
    function small
    function split
    function startsWith
    function strike
    function sub
    function substr
    function substring
    function sup
    function toLocaleLowerCase
    function toLocaleUpperCase
    function toLowerCase
    function toString
    function toUpperCase
    function trim
    function trimLeft
    function trimRight
    function valueOf
  function raw
function Symbol
  symbol asyncIterator
  function for
  symbol hasInstance
  symbol isConcatSpreadable
  symbol iterator
  function keyFor
  symbol match
  object prototype
    symbol @@toPrimitive
    symbol @@toStringTag
    function constructor
    function toString
    function valueOf
  symbol replace
  symbol search
  symbol species
  symbol split
  symbol toPrimitive
  symbol toStringTag
  symbol unscopables
function SyntaxError
  object prototype
    function constructor
    string message
    string name
    function toString
function TypeError
  object prototype
    function constructor
    string message
    string name
    function toString
function URIError
  object prototype
    function constructor
    string message
    string name
    function toString
function Uint16Array
  number BYTES_PER_ELEMENT
  object prototype
    number BYTES_PER_ELEMENT
    function constructor
function Uint32Array
  number BYTES_PER_ELEMENT
  object prototype
    number BYTES_PER_ELEMENT
    function constructor
function Uint8Array
  number BYTES_PER_ELEMENT
  object prototype
    number BYTES_PER_ELEMENT
    function constructor
function Uint8ClampedArray
  number BYTES_PER_ELEMENT
  object prototype
    number BYTES_PER_ELEMENT
    function constructor
function WeakMap
  object prototype
    symbol @@toStringTag
    function constructor
    function delete
    function get
    function has
    function set
function WeakSet
  object prototype
    symbol @@toStringTag
    function add
    function constructor
    function delete
    function has
function decodeURI
function decodeURIComponent
function encodeURI
function encodeURIComponent
function escape
function eval
function isFinite
function isNaN
function parseFloat
function parseInt
undefined undefined
function unescape
`;

  expected = expected.slice(1);  // Remove leading newline.

  if (expected !== result) {
    let resultLines = result.split('\n');
    let expectedLines = expected.split('\n');
    let length = Math.min(resultLines.length, expectedLines.length);
    for (let i = 0; i < length; ++i) {
      if (resultLines[i] !== expectedLines[i]) {
        print('Mismatch:');
        print(`  expected: ${expectedLines[i]}`);
        print(`  actual: ${resultLines[i]}`);
        break;  // Don't bother printing others, they're likely misaligned.
      }
    }
    if (resultLines.length !== expectedLines.length) {
      print(`expected lines: ${expectedLines.length}`);
      print(`actual lines: ${resultLines.length}`);
    }
    throw new Error('Mismatch!!!');
  }

})(this);
