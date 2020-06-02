// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

'use strict';

import {
  VIEW_BY_NONE,
  VIEW_BY_ZONE_NAME,
  VIEW_BY_ZONE_CATEGORY,

  KIND_ONLY_TOTALS,
  KIND_DETAILED_ALLOCATED,
  KIND_DETAILED_USED,
} from './details-selection.js';

defineCustomElement('global-timeline', (templateText) =>
 class GlobalTimeline extends HTMLElement {
  constructor() {
    super();
    const shadowRoot = this.attachShadow({mode: 'open'});
    shadowRoot.innerHTML = templateText;
  }

  $(id) {
    return this.shadowRoot.querySelector(id);
  }

  set data(value) {
    this._data = value;
    this.stateChanged();
  }

  get data() {
    return this._data;
  }

  set selection(value) {
    this._selection = value;
    this.stateChanged();
  }

  get selection() {
    return this._selection;
  }

  isValid() {
    return this.data && this.selection;
  }

  hide() {
    this.$('#container').style.display = 'none';
  }

  show() {
    this.$('#container').style.display = 'block';
  }

  stateChanged() {
    if (this.isValid()) {
      const isolate_data = this.data[this.selection.isolate];
      const peakAllocatedMemory = isolate_data.peakAllocatedMemory;
      this.$('#peak-memory-label').innerText = formatBytes(peakAllocatedMemory);
      this.drawChart();
    } else {
      this.hide();
    }
  }

  // getCategoryData() {
  //   const categories = Object.keys(this.selection.categories)
  //                          .map(k => this.selection.category_names.get(k));
  //   const labels = ['Time', ...categories];
  //   const chart_data = [labels];
  //   const isolate_data = this.data[this.selection.isolate];
  //   Object.keys(isolate_data.gcs).forEach(gc_key => {
  //     const gc_data = isolate_data.gcs[gc_key];
  //     const data_set = gc_data[this.selection.data_set].instance_type_data;
  //     const data = [];
  //     data.push(gc_data.time * kMillis2Seconds);
  //     Object.values(this.selection.categories).forEach(instance_types => {
  //       data.push(
  //           instance_types
  //               .map(instance_type => {
  //                 return data_set[instance_type].overall;
  //               })
  //               .reduce((accu, current) => accu + current, 0) /
  //           KB);
  //     });
  //     chart_data.push(data);
  //   });
  //   return chart_data;
  // }

  // getInstanceTypeData() {
  //   const instance_types =
  //       Object.values(this.selection.categories)
  //           .reduce((accu, current) => accu.concat(current), []);
  //   const labels = ['Time', ...instance_types];
  //   const chart_data = [labels];
  //   const isolate_data = this.data[this.selection.isolate];
  //   Object.keys(isolate_data.gcs).forEach(gc_key => {
  //     const gc_data = isolate_data.gcs[gc_key];
  //     const data_set = gc_data[this.selection.data_set].instance_type_data;
  //     const data = [];
  //     data.push(gc_data.time * kMillis2Seconds);
  //     instance_types.forEach(instance_type => {
  //       data.push(data_set[instance_type].overall / KB);
  //     });
  //     chart_data.push(data);
  //   });
  //   return chart_data;
  // }

  getZoneLabels(zone_names) {
    switch (this.selection.data_kind) {
      case KIND_DETAILED_ALLOCATED:
        return zone_names.map(name => {
          return {label: name + " (allocated)", type: 'number'};
        });

      case KIND_DETAILED_USED:
        return zone_names.map(name => {
          return {label: name + " (used)", type: 'number'};
        });

      case KIND_ONLY_TOTALS:
      default:
        // Don't show detailed per-zone information.
        return [];
    }
  }

  getZoneData() {
    const isolate_data = this.data[this.selection.isolate];
    const zone_names = isolate_data.sorted_zone_names;
    const data_view = this.selection.data_view;
    const data_kind = this.selection.data_kind;
    const zones_labels = this.getZoneLabels(zone_names);

    const totals_labels = (data_kind == KIND_ONLY_TOTALS)
        ? [
            {label: "Total allocated", type: "number"},
            {label: "Total used", type: "number"}
          ]
        : [
            {label: "Total allocated", type: "number"},
            {label: "Total used", type: "number"}
          ];

    const labels = [
      {label: "Time", type: "number"},
      ...totals_labels,
      ...zones_labels
    ];
    const chart_data = [labels];
    let k = 0;

    const timeStart = this.selection.timeStart;
    const timeEnd = this.selection.timeEnd;
    const filter_entries = timeStart >0 || timeEnd > 0;

    for (const [time, zone_data] of isolate_data.samples) {
      if (filter_entries && (time < timeStart || time > timeEnd)) continue;
      const active_zone_stats = Object.create(null);
      if (zone_data.zones !== undefined) {
//        zone_data.zones.forEach(zone => {
//          active_zone_stats[zone.name] = zone;
//        });

        for (const [zone_name, zone_stats] of zone_data.zones) {
          const current_stats = active_zone_stats[zone_name];
          if (current_stats === undefined) {
            active_zone_stats[zone_name] = zone_stats;
          } else {
            // We've got two zones with the same name.
            console.log("=== Duplicate zone names: " + zone_name);
            active_zone_stats[zone_name] = zone_stats;
          }
        }
      }

      const data = [];
      data.push(time * kMillis2Seconds);
//      if (data_kind == KIND_ONLY_TOTALS)
      {
        data.push(zone_data.allocated / KB);
        data.push(zone_data.used / KB);
      }
      if (zone_data.used > 30 * MB) {
        console.log("BOOOM!!!!");
      }

      if (data_kind != KIND_ONLY_TOTALS) {
        let total_used = 0;
        let total_allocated = 0;
        zone_names.forEach(zone => {
          const sample = active_zone_stats[zone];
          let used = null;
          let allocated = null;
          if (sample !== undefined) {
            used = sample.used / KB;
            allocated = sample.allocated / KB;

            total_used += sample.used;
            total_allocated += sample.allocated;
          }
          if (data_kind == KIND_DETAILED_ALLOCATED) {
            data.push(allocated);
          } else {
            // KIND_DETAILED_USED
            data.push(used);
          }
        });
        if ((zone_data.zones !== undefined) &&
            (total_used != zone_data.used || total_allocated != zone_data.allocated)) {
          console.log("Total used: " + total_used + " vs. " + zone_data.used);
          console.log("Total allocated: " + total_allocated + " vs. " + zone_data.allocated);
          // Stop iteration over zonetags.
          break;
        }
      }
//      console.log(data);
      chart_data.push(data);
      // Continue iteration over zonetags.
      // if (k > 10) break;
      // k++;
    }
    return chart_data;
  }

  getChartData() {
    switch (this.selection.data_view) {
      case VIEW_BY_NONE:
      case VIEW_BY_ZONE_CATEGORY:
//        return this.getCategoryData();
      case VIEW_BY_ZONE_NAME:
      default:
//        return this.getInstanceTypeData();
    }
    return this.getZoneData();
  }

  getChartOptions() {
    const options = {
      isStacked: true,
//      isStacked: 'relative',
      interpolateNulls: true,
      hAxis: {
        format: '###.##s',
        title: 'Time [s]',
      },
      vAxis: {
        format: '#,###KB',
        title: 'Memory consumption [KBytes]'
      },
      chartArea: {left:100, width: '85%', height: '70%'},
      legend: {position: 'top', maxLines: '1'},
      pointsVisible: true,
      pointSize: 3,
      explorer: {},
    };

    // Overlay total allocated/used points on top of the graph.
    const series = {}
    if (this.selection.data_kind == KIND_ONLY_TOTALS) {
      series[0] = {type: 'line', color: "red"};
      series[1] = {type: 'line', color: "blue"};
    } else {
      series[0] = {type: 'line', color: "red", lineDashStyle: [13, 13]};
      series[1] = {type: 'line', color: "blue", lineDashStyle: [13, 13]};
    }
    return Object.assign(options, {series: series});
  }

  drawChart() {
    console.assert(this.data, 'invalid data');
    console.assert(this.selection, 'invalid selection');

    const chart_data = this.getChartData();

    const data = google.visualization.arrayToDataTable(chart_data);
    const options = this.getChartOptions();
    const chart = new google.visualization.AreaChart(this.$('#chart'));
    this.show();
    chart.draw(data, google.charts.Line.convertOptions(options));
  }
});
