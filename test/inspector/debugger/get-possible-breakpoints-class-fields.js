// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-public-fields --harmony-static-fields

let { session, contextGroup, Protocol } = InspectorTest.start(
  "Test for Debugger.getPossibleBreakpoints in class fields"
);

Protocol.Runtime.enable();
Protocol.Debugger.enable();

function dumpAllLocations(message, source, lineOffset, columnOffset) {
  if (message.error) {
    InspectorTest.logMessage(message);
    return;
  }

  lineOffset = lineOffset || 0;
  columnOffset = columnOffset || 0;

  var sourceLines = source.split("\n");
  var lineOffsets = Array(sourceLines.length).fill(0);
  for (var location of message.result.locations) {
    var lineNumber = location.lineNumber - lineOffset;
    var columnNumber =
      lineNumber !== 0
        ? location.columnNumber
        : location.columnNumber - columnOffset;
    var line = sourceLines[lineNumber] || "";
    var offset = lineOffsets[lineNumber];
    line =
      line.slice(0, columnNumber + offset) +
      "#" +
      line.slice(columnNumber + offset);
    ++lineOffsets[lineNumber];
    sourceLines[lineNumber] = line;
  }
  InspectorTest.log(sourceLines.join("\n"));
  return message;
}

function compileScript(source, origin) {
  var promise = Protocol.Debugger.onceScriptParsed().then(
    message => message.params.scriptId
  );
  if (!origin) origin = { name: "", line_offset: 0, column_offset: 0 };
  contextGroup.addScript(
    source,
    origin.line_offset,
    origin.column_offset,
    origin.name
  );
  return promise;
}

InspectorTest.runAsyncTestSuite([
  async function simpleClassFields() {
    const source = "class X {\n x = 1;\n y = 2;\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldsWithFunctionCallInInitializer() {
    const source = "class X {\n x = foo();\n y = 2;\n z = bar();\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldsWithConstructor() {
    const source =
      "class X {\n x = foo();\n y = 2;\n z = bar();\n constructor() { this.x; }\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldsWithConstructorInTheMiddle() {
    const source =
      "class X {\n x = foo();\n y = 2;\n constructor() { this.x; };\n z = bar();\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldsWithMethods() {
    const source = "class X {\n x = 1;\n foo() {}\n y = 2;\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldsWithIIFEInitializer() {
    const source =
      "class X {\n x = (function() { foo(); })();\n y = (() => { bar(); })();\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldWithFunctionDeclaration() {
    const source = "class X {\n x = function() { foo(); }\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldWithAsyncFunctionDeclaration() {
    const source = "class X {\n x = async function() { await foo(); }\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldWithArrowFunctionDeclaration() {
    const source = "class X {\n x = () => { foo(); };\n y = () => bar();\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldWithAsyncArrowFunctionDeclaration() {
    const source =
      "class X {\n x = async () => { await foo(); };\n y = async () => await bar();\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldsWithComputedProp() {
    const source = "class X {\n [x] = 1;\n [foo()] = 2;\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldsWithSpread() {
    const source = "class X {\n [x] = [...this];\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldsWithoutInitializer() {
    const source = "class X {\n x;\n [foo()];\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function classFieldsWithGeneratorIntializer() {
    const source = "class X {\n x = function* () { yield 1; };\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function simpleStaticClassFields() {
    const source = "class X {\n static x = 1;\n static y = 2;\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldsWithFunctionCallInInitializer() {
    const source =
      "class X {\n static x = foo();\n static y = 2;\n static z = bar();\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldsWithConstructor() {
    const source =
      "class X {\n static x = foo();\n static y = 2;\n static z = bar();\n constructor() { this.x; }\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldsWithConstructorInTheMiddle() {
    const source =
      "class X {\n static x = foo();\n static y = 2;\n constructor() { this.x; };\n static z = bar();\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldsWithMethods() {
    const source = "class X {\n static x = 1;\n static foo() {}\n bar() {} static y = 2;\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldsWithIIFEInitializer() {
    const source =
      "class X {\n static x = (function() { foo(); })();\n static y = (() => { bar(); })();\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldWithFunctionDeclaration() {
    const source = "class X {\n static x = function() { foo(); }\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldWithAsyncFunctionDeclaration() {
    const source =
      "class X {\n static x = async function() { await foo(); }\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldWithArrowFunctionDeclaration() {
    const source =
      "class X {\n static x = () => { foo(); };\n static y = () => bar();\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldWithAsyncArrowFunctionDeclaration() {
    const source =
      "class X {\n static x = async () => { await foo(); };\n static y = async () => await bar();\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldsWithComputedProp() {
    const source = "class X {\n static [x] = 1;\n static [foo()] = 2;\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldsWithSpread() {
    const source = "class X {\n static [x] = [...this];\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldsWithoutInitializer() {
    const source = "class X {\n static x;\n static [foo()];\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldsWithGeneratorIntializer() {
    const source = "class X {\n static x = function* () { yield 1; };\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  },

  async function staticClassFieldsAndInstanceFields() {
    const source =
      "class X {\n static x = 1;\n y = 2;\n static [z] = 3;\n [p] = 4;\n static [foo()] = 5;\n [bar()] = 6;\n}";
    let scriptId = await compileScript(source);

    let message = await Protocol.Debugger.getPossibleBreakpoints({
      start: { lineNumber: 0, columnNumber: 0, scriptId: scriptId }
    });

    dumpAllLocations(message, source);
  }
]);
