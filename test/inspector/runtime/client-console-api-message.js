// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} = InspectorTest.start('Checks that we passed correct arguments in ' +
  'V8InspectorClient::consoleAPIMessage. Note: lines and columns are 1-based.');

contextGroup.addScript(`
function consoleTrace() {
  function a() {
    function b() {
      console.trace(239);
    }
    b();
  }
  a();
}
function consoleValueFormats() {
  const values = getValues();
  for (let i = 0; i < values.length; i++) {
    let name = Object.keys(values[i])[0];
    let v = values[i][name];
    console.log('<<<'+name+':'+typeof v);
    console.log(v);
    console.log('d %d', v);
    console.log('i %i', v);
    console.log('f %f', v);
    console.log('s %s', v);
    console.log('o %o', v);
    console.log('O %O', v);
  }
}
function consoleArguments() {
  // basic cases
  console.log();
  console.log('first', 'second', 'third');
  console.log('%d %i %f %s %o %O', 1, 2, 3, 4, 5, 6);
  // ignored/omitted format cases
  console.log('No CSS here:%c', 'font-style: italic;');
  console.log('[.0-9] is ignored, the result is 99: %.0123456789d', 99);
  // unusual inputs
  console.log('no argument%s given');
  console.log('%x is invalid, %s is not', 'this');
  console.log('%x is', 'invalid');
  console.log('one(%d) unused', 1, 'argument');
  console.log('ran %s %s %s %s', 'out', 'of', 'arguments');
  console.log(function(){return '%s'}, 'first arg is not a string');
  console.log(new String('%s'), 'first arg is string object');
  console.log('first %%s %s', 'works, second %s', 'does nothing');
  // %% escape cases
  console.log('no more %s, still need to escape %%a %%b %%c', 'args');
  console.log('%%a %%b %%c are escaped, %s is not', 'this');
  console.log('%%d is not escaped, since theres no args');
  console.log('%%d is escaped, since theres an', 'arg');
  console.log('%123', 'arg');
  console.log('%45%', 'arg');
  console.log('%', 'arg');
}
function getValues() {
  return [
    { 'zero':0.0 },
    { 'one':1.123456789012345679 },
    { 'one_short':1.1234 },
    { 'big':123456789.12345678901234567890123456789 },
    { 'big_short':123456789.1234 },
    { 'huge'      :12345678901234567890123456789 },
    { 'huge_short':12340000000000000000000000000 },
    { '-zero':-0.0 },
    { '-one':-1.12345678901234567890123456789 },
    { '-big':-123456789.12345678901234567890123456789 },
    { '-huge':-12345678901234567890123456789 },
    { 'Number Object':new Number(1.12345678901234567890123456789) },
    { 'Number Object Inf':new Number(1/0) },
    { 'BigInt':12345678901234567890123456789n },
    { '-BigInt':-12345678901234567890123456789n },
    { 'NaN':Math.sqrt(-1) },
    { 'Infinity':1/0 },
    { '-Infinity':-1/0 },
    { 'string':'astring'},
    { 'string object': new String('bstring')},
    { 'numeric_string':'1.1234'},
    { 'true':true },
    { 'false':false },
    { 'Boolean Object':new Boolean(true) },
    { 'undefined':undefined },
    { 'null':null },
    { 'empty Object':{} },
    { 'Object':{a:1} },
    { 'empty Array':[] },
    { 'Array':[1,2,3] },
    { 'Symbol':Symbol('a') },
    { 'Proxy':new Proxy({}, {}) },
 ];
}
`, 7, 73);

Protocol.Runtime.enable();
utils.setLogConsoleApiMessageCalls(true);
(async function test() {
  Protocol.Runtime.evaluate({expression: 'console.log(42)'});
  await Protocol.Runtime.onceConsoleAPICalled()
  Protocol.Runtime.evaluate({expression: 'consoleTrace()'});
  await Protocol.Runtime.onceConsoleAPICalled()
  Protocol.Runtime.evaluate({expression: 'consoleValueFormats()'});
  await Protocol.Runtime.onceConsoleAPICalled();
  Protocol.Runtime.evaluate({expression: 'consoleArguments()'});
  await Protocol.Runtime.onceConsoleAPICalled();
  InspectorTest.completeTest();
})();
