// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags:

const explore =function() {
  const apply = Reflect.apply;
  const shift = Function.prototype.call.bind(Array.prototype.shift);
  const push = Function.prototype.call.bind(Array.prototype.push);
  function EmptyArray() {
      let array = [];
      return array;
  }
  const OP_CALL_FUNCTION = 'CALL_FUNCTION';
  function GuardedAction(operation, inputs = EmptyArray()) {
      this.operation = operation;
      this.inputs = inputs;
  }
  function SpecialInput(name) {
      return { special: { name } };
  }
  function getSpecialInputName(input) { return input.special.name; }
  const ACTION_HANDLERS = {
    [OP_CALL_FUNCTION]: (inputs, currentThis) => { let f = shift(inputs); return apply(f, currentThis, inputs); },
  };
  function execute(action, context) {
      let concreteInputs = EmptyArray();
      for (let i = 0; i < action.inputs.length; i++) {
          let input = action.inputs[i];
{
              let name = getSpecialInputName(input);
              push(concreteInputs, context.specialValues[name]);
          }
      }
      let handler = ACTION_HANDLERS[action.operation];
          context.output = handler(concreteInputs, context.currentThis);
  }
  function hasActionFor() {
  }
  function getActionFor() {
  }
  let Inputs = {
  }
  function shouldTreatAsConstructor() {
  }
  function exploreFunction() {
      let inputs = EmptyArray();
      push(inputs, exploredValueInput);
      let operation = shouldTreatAsConstructor() ? OP_CONSTRUCT : OP_CALL_FUNCTION;
      return new GuardedAction(operation, inputs);
  }
  function exploreValue( v) {
{
          return exploreFunction();
      }
  }
  function explore(id, v, currentThis, args) {
      exploredValueInput = new SpecialInput("exploredValue");
      if (hasActionFor()) {
      } else {
          action = exploreValue(id, v);
      }
      let context = { arguments: args, specialValues: { "exploredValue": v }, currentThis: currentThis };
      let success = execute(action, context);
  }
  function exploreWithErrorHandling(id, v, thisValue) {
      try {
          explore(id, v);
      } catch (e) {
      }
  }
  return exploreWithErrorHandling;
}();
function f4(a5, a6, a7) {
  console.log("Recursion?:");
  explore("v95", a7, this, []);
  const v9 = d8.test;
  v9.installConditionalFeatures();
  v9.enableJSPI();
  console.log("Hello World");
  this.WebAssembly = this;
}
f4(f4, 256, f4);
