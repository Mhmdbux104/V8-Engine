// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --no-stress-incremental-marking --expose-heap-profiler

let {session, contextGroup, Protocol} = InspectorTest.start(
    'Tests heap profiler extension.');

const kNodeNameOffset = 1;
const kNodeIdOffset = 2;
const kNodeSize = 7;

function getNodeName(snapshot, nodeIndex) {
  return snapshot['strings'][snapshot['nodes'][nodeIndex + kNodeNameOffset]];
}

function getNodeId(snapshot, nodeIndex) {
  return snapshot['nodes'][nodeIndex + kNodeIdOffset];
}

function getNodeById(snapshot, id) {
  let count = snapshot['nodes'].length / kNodeSize;
  for (let i = 0; i < count; i++) {
    if (getNodeId(snapshot, i * kNodeSize) == id) return i * kNodeSize;
  }
  InspectorTest.log(`Cannot find node ${id}`);
  return 0;
}

contextGroup.addScript(`
class Class1 {}
var class1Instance = new Class1();
//# sourceURL=test.js`);

Protocol.HeapProfiler.enable();

InspectorTest.runAsyncTestSuite([
  async function testHeapProfilerExtension() {
    let snapshot_string = '';
    function onChunk(message) {
      snapshot_string += message['params']['chunk'];
    }
    Protocol.HeapProfiler.onAddHeapSnapshotChunk(onChunk)
    await Protocol.HeapProfiler.takeHeapSnapshot({ reportProgress: false })
    let snapshot = JSON.parse(snapshot_string);

    InspectorTest.log('Evaluating \'getHeapSnapshotID(class1Instance)\'');
    var {result:{result}} = await Protocol.Runtime.evaluate({
      expression:'getHeapSnapshotID(class1Instance)'});
    var ok = result.type === 'number' && result.value !== 0;
    if (ok) {
      var snapshotNode = getNodeById(snapshot, result.value);
      ok = snapshotNode !== 0 && getNodeName(snapshot, snapshotNode) === 'Class1';
    }
    if (ok) {
      InspectorTest.log('Result is correct.');
    } else {
      InspectorTest.log('Result is incorrect:');
      InspectorTest.logMessage(result);
    }

    InspectorTest.log('Evaluating \'getHeapSnapshotID([])\'');
    var {result:{result}} = await Protocol.Runtime.evaluate({
      expression:'getHeapSnapshotID([])'});
    InspectorTest.logMessage(result);
  }
]);
