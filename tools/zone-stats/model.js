// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

'use strict';

export class Isolate {
  constructor(address) {
    this.address = address;
    this.start = null;
    this.end = null;
    this.peakUsageTime = null;
    // Maps zone name to per-zone statistics.
    this.zones = new Map();
    // Zone names sorted by memory usage (from low to high).
    this.sorted_zone_names = [];
    // Maps time to total and per-zone memory usages.
    this.samples = new Map();

    this.peakAllocatedMemory = 0;

    // // Maps zone name to their max memory consumption.
    // this.zonePeakMemory = Object.create(null);
    // // Peak memory consumed by a single zone.
    // this.singleZonePeakMemory = 0;
  }

  finalize() {
    this.samples.forEach(sample => this.finalizeSample(sample));
    this.start = Math.floor(this.start);
    this.end = Math.ceil(this.end);
    this.sortZoneNamesByPeakMemory();
  }

  getLabel() {
    let label = `${this.address}: `;
    label += ` peak=${formatBytes(this.peakAllocatedMemory)}`
    return label;
  }

  finalizeSample(sample) {
    const time = sample.time;
    if (this.start == null) {
      this.start = time;
      this.end = time;
    } else {
      this.end = Math.max(this.end, time);
    }

    const allocated = sample.allocated;
    if (allocated > this.peakAllocatedMemory) {
      this.peakUsageTime = time;
      this.peakAllocatedMemory = allocated;
    }

    const sample_zones = sample.zones;
    if (sample_zones !== undefined) {
      sample.zones.forEach((zone_sample, zone_name) => {
        let zone_stats = this.zones.get(zone_name);
        if (zone_stats === undefined) {
          zone_stats = {max_allocated: 0, max_used: 0};
          this.zones.set(zone_name, zone_stats);
        }

        zone_stats.max_allocated =
            Math.max(zone_stats.max_allocated, zone_sample.allocated);
        zone_stats.max_used = Math.max(zone_stats.max_used, zone_sample.used);
      });
    }
  }

  // finalizeDataSet(data_set) {
  //   // Create a ranked instance type array that sorts instance types by
  //   // memory size (overall).
  //   let data = data_set.instance_type_data;
  //   let ranked_instance_types =
  //       [...data_set.non_empty_instance_types].sort((a, b) => {
  //         return data[a].overall - data[b].overall;
  //       });
  //   // Reassemble the instance_type list sorted by size.
  //   let sorted_data = Object.create(null);
  //   let max = 0;
  //   ranked_instance_types.forEach((name) => {
  //     let entry = sorted_data[name] = data[name];
  //     max = Math.max(max, entry.overall);
  //   });
  //   data_set.instance_type_data = data;
  //   data_set.singleZonePeakMemory = max;

  //   Object.entries(data_set.instance_type_data).forEach(([name, entry]) => {
  //     this.checkHistogram(
  //         name, entry, data_set.bucket_sizes, 'histogram', ' overall');
  //     this.checkHistogram(
  //         name, entry, data_set.bucket_sizes, 'over_allocated_histogram',
  //         ' over_allocated');
  //   });
  // }

  // Check that a lower bound for histogram memory does not exceed the
  // overall counter.
  checkHistogram(type, entry, bucket_sizes, histogram, overallProperty) {
    let sum = 0;
    for (let i = 1; i < entry[histogram].length; i++) {
      sum += entry[histogram][i] * bucket_sizes[i - 1];
    }
    const overall = entry[overallProperty];
    if (sum >= overall) {
      console.error(
          `${type}: sum('${histogram}') > overall (${sum} > ${overall})`);
    }
  }

  sortZoneNamesByPeakMemory() {
    let entries = [...this.zones.keys()];
    entries.sort((a, b) =>
      this.zones.get(a).max_allocated - this.zones.get(b).max_allocated
    );
    this.sorted_zone_names = entries;

    let max = 0;
    for (let [key, value] of entries) {
//      this.zonePeakMemory[key] = value;
      max = Math.max(max, value);
    }
    this.singleZonePeakMemory = max;
  }

  getInstanceTypePeakMemory(type) {
    if (!(type in this.zonePeakMemory)) return 0;
    return this.zonePeakMemory[type];
  }

  getSamplesInRange(timeStart, timeEnd) {
    timeStartSelect
  }
}
