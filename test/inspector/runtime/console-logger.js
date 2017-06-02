// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} = InspectorTest.start('Tests console.logger');

InspectorTest.runAsyncTestSuite([
  async function testLoggerMethod() {
    InspectorTest.log('console.logger description:');
    var {result:{result}} = await Protocol.Runtime.evaluate({
      expression: 'console.logger'});
    InspectorTest.logMessage(result);

    InspectorTest.log('console.logger() methods:');
    var {result:{result:{value}}} = await Protocol.Runtime.evaluate({
      expression: 'Object.keys(console.logger())', returnByValue: true});
    InspectorTest.logMessage(value);
  },

  async function testDefaultLogger() {
    await Protocol.Runtime.enable();
    Protocol.Runtime.evaluate({expression: 'console.log(239)'});
    var {params:{logger}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.log(logger);
    Protocol.Runtime.evaluate({expression: 'console.info(239)'});
    var {params:{logger}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.log(logger);
    Protocol.Runtime.evaluate({expression: 'console.debug(239)'});
    var {params:{logger}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.log(logger);
    await Protocol.Runtime.evaluate({expression: 'console.clear()'});
    await Protocol.Runtime.disable();
  },

  async function testAnonymousLogger() {
    await Protocol.Runtime.enable();
    Protocol.Runtime.evaluate({expression: 'console.logger().log(239)'});
    var {params:{logger}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.log(logger);
    Protocol.Runtime.evaluate({expression: 'console.logger().info(239)'});
    var {params:{logger}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.log(logger);
    Protocol.Runtime.evaluate({expression: 'console.logger().debug(239)'});
    var {params:{logger}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.log(logger);
    await Protocol.Runtime.evaluate({expression: 'console.logger().clear()'});
    await Protocol.Runtime.disable();
  },

  async function testNamedLogger() {
    await Protocol.Runtime.enable();
    Protocol.Runtime.evaluate({expression: `
      var logger = console.logger('named-logger');
      logger.log(239);
      logger.info(239);
      logger.debug(239);
    `});
    var {params:{logger}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.log(logger);
    var {params:{logger}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.log(logger);
    var {params:{logger}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.log(logger);
    await Protocol.Runtime.evaluate({expression: 'console.clear()'});
    await Protocol.Runtime.disable();
  },

  async function testTwoLoggersWithTheSameName() {
    await Protocol.Runtime.enable();
    Protocol.Runtime.evaluate({expression: 'console.logger(\'named-logger\').log(239)'});
    var {params:{logger}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.log(logger);
    Protocol.Runtime.evaluate({expression: 'console.logger(\'named-logger\').log(239)'});
    var {params:{logger}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.log(logger);
    await Protocol.Runtime.evaluate({expression: 'console.clear()'});
    await Protocol.Runtime.disable();
  },

  async function testConsoleCountInDifferentLoggers() {
    await Protocol.Runtime.enable();
    Protocol.Runtime.evaluate({expression: 'console.logger(\'named-logger\').count(239)'});
    var {params:{args}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.logMessage(args);
    Protocol.Runtime.evaluate({expression: 'console.logger(\'named-logger\').count(239)'});
    var {params:{args}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.logMessage(args);
    await Protocol.Runtime.evaluate({expression: 'console.clear()'});
    await Protocol.Runtime.disable();
  },

  async function testConsoleCountForNamedLogger() {
    await Protocol.Runtime.enable();
    Protocol.Runtime.evaluate({expression: `
      var logger = console.logger('named-logger');
      logger.count(239);
      logger.count(239);
    `});
    var {params:{args}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.logMessage(args);
    var {params:{args}} = await Protocol.Runtime.onceConsoleAPICalled();
    InspectorTest.logMessage(args);
    await Protocol.Runtime.evaluate({expression: 'console.clear()'});
    await Protocol.Runtime.disable();
  }
]);
