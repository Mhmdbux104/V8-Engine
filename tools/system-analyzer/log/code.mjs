// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
import {formatBytes, formatDurationMicros} from '../helper.mjs';

import {LogEntry} from './log.mjs';

export class DeoptLogEntry extends LogEntry {
  constructor(
      type, time, entry, deoptReason, deoptLocation, scriptOffset,
      instructionStart, codeSize, inliningId) {
    super(type, time);
    this._entry = entry;
    this._reason = deoptReason;
    this._location = deoptLocation;
    this._scriptOffset = scriptOffset;
    this._instructionStart = instructionStart;
    this._codeSize = codeSize;
    this._inliningId = inliningId;
    this.fileSourcePosition = undefined;
  }

  get reason() {
    return this._reason;
  }

  get location() {
    return this._location;
  }

  get entry() {
    return this._entry;
  }

  get code() {
    return this._entry?.logEntry;
  }

  get functionName() {
    return this._entry.functionName;
  }

  static get propertyNames() {
    return [
      'type', 'reason', 'functionName', 'sourcePosition',
      'functionSourcePosition', 'script', 'code'
    ];
  }
}

class FunctionExecution {
  constructor(startTime) {
    this._startTime = startTime;
    this._endTime = -1;
  }

  get hasEndTime() {
    return this._endTime != -1;
  }

  get startTime() {
    return this._startTime;
  }

  set endTime(endTime) {
    this._endTime = endTime;
  }

  get duration() {
    if (this._endTime == -1) {
      throw new Error('Function without end time');
    }
    return this._endTime - this._startTime;
  }
};

export class CodeLogEntry extends LogEntry {
  constructor(type, time, kindName, kind, entry) {
    super(type, time);
    this._kind = kind;
    this._kindName = kindName;
    this._entry = entry;
    this._executions = [];
    this._childDurationSum = 0;
    this._lastDuration = -1;
    entry.logEntry = this;
  }

  get kind() {
    return this._kind;
  }

  get isBuiltinKind() {
    return this._kindName === 'Builtin';
  }

  get kindName() {
    return this._kindName;
  }

  get entry() {
    return this._entry;
  }

  get functionName() {
    return this._entry.functionName ?? this._entry.getRawName();
  }

  get size() {
    return this._entry.size;
  }

  get source() {
    return this._entry?.getSourceCode() ?? '';
  }

  get code() {
    return this._entry?.source?.disassemble;
  }

  get variants() {
    const entries = Array.from(this.entry?.func?.codeEntries ?? []);
    return entries.map(each => each.logEntry);
  }

  get executionCount() {
    return this._executions.length;
  }

  toString() {
    return `Code(${this.type})`;
  }

  get toolTipDict() {
    const dict = super.toolTipDict;
    dict.size = formatBytes(dict.size);
    dict.durationSum = formatDurationMicros(dict.durationSum);
    dict.selfDurationSum = formatDurationMicros(dict.selfDurationSum);
    dict.firstExecutionStartTime =
        formatDurationMicros(dict.firstExecutionStartTime);
    return dict;
  }

  startExecution(startTime) {
    this._executions.push(new FunctionExecution(startTime));
  }

  endExecution(endTime) {
    // If the function is recursive, later executions end first. Find the top-
    // most execution which hasn't ended yet.
    for (let i = this._executions.length - 1; i >= 0; --i) {
      if (!this._executions[i].hasEndTime) {
        this._executions[i].endTime = endTime;
        this._lastDuration = this._executions[i].duration;
        return;
      }
    }
    throw new Error('Function end without matching function start');
  }

  endUnfinishedExecutions(endTime) {
    for (let execution of this._executions) {
      if (!execution.hasEndTime) {
        execution.endTime = endTime;
      }
    }
  }

  addChildDuration(duration) {
    this._childDurationSum += duration;
  }

  // Duration of the most recently ended execution (which might or might not be
  // the last one in this._executions - for recursive functions, it's not).
  get lastDuration() {
    if (this._lastDuration == -1) {
      throw new Error('Querying duration for a function which hasn\'t ended');
    }
    return this._lastDuration;
  }

  get durationSum() {
    let sum = 0;
    for (let e of this._executions) {
      sum += e.duration;
    }
    return sum;
  }

  get selfDurationSum() {
    if (this.durationSum < this._childDurationSum) {
      throw new Error('Function with child duration > duration');
    }
    return this.durationSum - this._childDurationSum;
  }

  get firstExecutionStartTime() {
    if (this._executions.length > 0) {
      return this._executions[0].startTime;
    }
    return -1;
  }

  static get propertyNames() {
    return [
      'functionName', 'sourcePosition', 'kindName', 'size', 'type', 'kind',
      'script', 'source', 'code', 'variants', 'durationSum', 'selfDurationSum',
      'firstExecutionStartTime', 'executionCount'
    ];
  }
}

export class SharedLibLogEntry extends LogEntry {
  constructor(entry) {
    super('SHARED_LIB', 0);
    this._entry = entry;
  }

  get name() {
    return this._entry.name;
  }

  get entry() {
    return this._entry;
  }

  toString() {
    return `SharedLib`;
  }

  static get propertyNames() {
    return ['name'];
  }
}
