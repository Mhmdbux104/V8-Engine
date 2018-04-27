// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

class SelectionBroker {
  constructor(sourceResolver) {
    this.brokers = [];
    this.dispatching = false;
    this.sourceResolver = sourceResolver;
  };

  addSelectionHandler(handler) {
    this.brokers.push(handler);
  }

  broadcastSelect(from, locations, selected) {
    let broker = this;
    if (broker.dispatching) return;
    console.log("broadcastSelect", from, locations, selected)
    try {
      broker.dispatching = true;
      let enrichLocations = function (locations) {
        let result = [];
        for (let location of locations) {
          let newLocation = {};
          if (location.pos_start != undefined) {
            newLocation.pos_start = location.pos_start;
          }
          if (location.pos_end != undefined) {
            newLocation.pos_end = location.pos_end;
          }
          if (location.node_id != undefined) {
            newLocation.node_id = location.node_id;
          }
          if (location.block_id != undefined) {
            newLocation.block_id = location.block_id;
          }
          if (location.inliningId != undefined) {
            newLocation.inliningId = location.inliningId;
          }
          if (location.scriptOffset != undefined) {
            newLocation.scriptOffset = location.scriptOffset;
          }
          if (newLocation.pos_start == undefined &&
            newLocation.pos_end == undefined &&
            newLocation.node_id != undefined) {
            broker.sourceResolver.addRangeFromNodeId(newLocation);
          }
          if (!result.find((o) => {
            return o.pos_start == newLocation.pos_start &&
              o.pos_end == newLocation.pos_end &&
              o.block_id == newLocation.block_id &&
              o.inliningId == newLocation.inliningId &&
              o.scriptOffset == newLocation.scriptOffset;
          })) {
            result.push(newLocation);
          }
        }
        return result;
      }
      locations = enrichLocations(locations);
      for (var b of this.brokers) {
        if (b != from) {
          b.brokeredSelect(locations, selected);
        }
      }
    }
    finally {
      broker.dispatching = false;
    }
  }

  broadcastClear(from) {
    if (this.dispatching) return;
    try {
      this.dispatching = true;
      this.brokers.forEach(function (b) {
        if (b != from) {
          b.brokeredClear();
        }
      });
    } finally {
      this.dispatching = false;
    }
  }
}
