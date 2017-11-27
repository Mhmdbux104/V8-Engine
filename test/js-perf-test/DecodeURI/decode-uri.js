// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

var result;

var decodedOneByte = "abc##def¢¢hig";
var decodedTwoByte = "abc💩💩def™™hig";
var decodedOneTwoByte = "abc💩def™hig";
var encodedOneByte = "abc%23#def%C2%A2¢hig";
var encodedTwoByte = "abc%F0%9F%92%A9💩def%E2%84%A2™hig";
var encodedOneTwoByte = "abc%F0%9F%92%A9def%E2%84%A2hig";

var uri;
var decoded;

new BenchmarkSuite('DecodeURI (empty)', [1000], [
  new Benchmark('decodeURI (empty)', false, false, 0,
    DecodeURI, Setup('', '', 0), TearDown),
  new Benchmark('decodeURIComponent (empty)', false, false, 0,
    DecodeURIComponent, Setup('', '', 0), TearDown),
]);

new BenchmarkSuite('DecodeURI (no octets, short)', [1000], [
  new Benchmark('decodeURI (no octets, short)', false, false, 0,
    DecodeURI, Setup('test', 'test', 2), TearDown),
  new Benchmark('decodeURIComponent (no octets, short)', false, false, 0,
    DecodeURIComponent, Setup('test', 'test', 2), TearDown),
]);

new BenchmarkSuite('DecodeURI (no octets, medium)', [1000], [
  new Benchmark('decodeURI (no octets, medium)', false, false, 0,
    DecodeURI, Setup('test', 'test', 50), TearDown),
  new Benchmark('decodeURIComponent (no octets, medium)', false, false, 0,
    DecodeURIComponent, Setup('test', 'test', 50), TearDown),
]);

new BenchmarkSuite('DecodeURI (no octets, long)', [1000], [
  new Benchmark('decodeURI (no octets, long)', false, false, 0,
    DecodeURI, Setup('test', 'test', 400), TearDown),
  new Benchmark('decodeURIComponent (no octets, long)', false, false, 0,
    DecodeURIComponent, Setup('test', 'test', 400), TearDown),
]);

new BenchmarkSuite('DecodeURI (one byte, short)', [1000], [
  new Benchmark('decodeURI (one byte, short)', false, false, 0,
    DecodeURI, Setup(encodedOneByte, decodedOneByte, 2), TearDown),
  new Benchmark('decodeURIComponent (one byte, short)', false, false, 0,
    DecodeURIComponent, Setup(encodedOneByte, decodedOneByte, 2), TearDown),
]);

new BenchmarkSuite('DecodeURI (two byte, short)', [1000], [
  new Benchmark('decodeURI (two byte, short)', false, false, 0,
    DecodeURI, Setup(encodedTwoByte, decodedTwoByte, 2), TearDown),
  new Benchmark('decodeURIComponent (two byte, short)', false, false, 0,
    DecodeURIComponent, Setup(encodedTwoByte, decodedTwoByte, 2), TearDown),
]);

new BenchmarkSuite('DecodeURI (one to two byte, short)', [1000], [
  new Benchmark('decodeURI (one to two byte, short)', false, false, 0,
    DecodeURI, Setup(encodedOneTwoByte, decodedOneTwoByte, 2), TearDown),
  new Benchmark('decodeURIComponent (one to two byte, short)', false, false, 0,
    DecodeURIComponent, Setup(encodedOneTwoByte, decodedOneTwoByte, 2), TearDown),
]);

new BenchmarkSuite('DecodeURI (one byte, medium)', [1000], [
  new Benchmark('decodeURI (one byte, medium)', false, false, 0,
    DecodeURI, Setup(encodedOneByte, decodedOneByte, 50), TearDown),
  new Benchmark('decodeURIComponent (one byte, medium)', false, false, 0,
    DecodeURIComponent, Setup(encodedOneByte, decodedOneByte, 50), TearDown),
]);

new BenchmarkSuite('DecodeURI (two byte, medium)', [1000], [
  new Benchmark('decodeURI (two byte, medium)', false, false, 0,
    DecodeURI, Setup(encodedTwoByte, decodedTwoByte, 50), TearDown),
  new Benchmark('decodeURIComponent (two byte, medium)', false, false, 0,
    DecodeURIComponent, Setup(encodedTwoByte, decodedTwoByte, 50), TearDown),
]);

new BenchmarkSuite('DecodeURI (one to two byte, medium)', [1000], [
  new Benchmark('decodeURI (one to two byte, medium)', false, false, 0,
    DecodeURI, Setup(encodedOneTwoByte, decodedOneTwoByte, 50), TearDown),
  new Benchmark('decodeURIComponent (one to two byte, medium)', false, false, 0,
    DecodeURIComponent, Setup(encodedOneTwoByte, decodedOneTwoByte, 50), TearDown),
]);

new BenchmarkSuite('DecodeURI (one byte, long)', [1000], [
  new Benchmark('decodeURI (one byte, long)', false, false, 0,
    DecodeURI, Setup(encodedOneByte, decodedOneByte, 400), TearDown),
  new Benchmark('decodeURIComponent (one byte, long)', false, false, 0,
    DecodeURIComponent, Setup(encodedOneByte, decodedOneByte, 400), TearDown),
]);

new BenchmarkSuite('DecodeURI (two byte, long)', [1000], [
  new Benchmark('decodeURI (two byte, long)', false, false, 0,
    DecodeURI, Setup(encodedTwoByte, decodedTwoByte, 400), TearDown),
  new Benchmark('decodeURIComponent (two byte, long)', false, false, 0,
    DecodeURIComponent, Setup(encodedTwoByte, decodedTwoByte, 400), TearDown),
]);

new BenchmarkSuite('DecodeURI (one to two byte, long)', [1000], [
  new Benchmark('decodeURI (one to two byte, long)', false, false, 0,
    DecodeURI, Setup(encodedOneTwoByte, decodedOneTwoByte, 400), TearDown),
  new Benchmark('decodeURIComponent (one to two byte, long)', false, false, 0,
    DecodeURIComponent, Setup(encodedOneTwoByte, decodedOneTwoByte, 400), TearDown),
]);

function Setup(encodedURI, decodedURI, repeats) {
  return function() {
    uri = encodedURI.repeat(repeats);
    decoded = decodedURI;//.repeat(repeats);
    result = undefined;
  };
}

function TearDown() {
  return result === decoded;
}

function DecodeURI() {
  result = decodeURI(uri);
}

function DecodeURIComponent() {
  result = decodeURIComponent(uri);
}
