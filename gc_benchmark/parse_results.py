// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import sys
import csv
import re

class SystemState:
    def __init__(self, time):
      self.time = time
      self.fan_speed_rpm = 0
      self.fan_speed_pct = 0
      self.temperature1 = 0
      self.temperature2 = 0
      self.energy = 0
      self.cpu_frequency = 0
      self.cpu_utilization = 0

class GCEvent:
    def __init__(self, time):
      self.time = time
      self.id = 0
      self.pause = 0
      self.main_mark = 0
      self.background_mark = 0
      self.heap_size = 0
    def mark(self):
      return self.main_mark + self.background_mark
    def marking_speed(self):
      return self.heap_size / self.mark()

def parse_time(time):
  [hh, mm, ss] = time.split(":")
  return (int(hh) * 60 + int(mm)) * 60 + int(ss)

def parse_intel_power_gadget_log(filename, system_state_by_time):
  system_states_by_time = {}
  with open(filename) as f:
    reader = csv.reader(f)
    idx = {}
    for row in reader:
      if not idx:
        for i in xrange(len(row)):
          idx[row[i]] = i
      else:
        time = parse_time(row[idx["System Time"]][:8])
        if not time in system_states_by_time:
          system_states_by_time[time] = []
        system_state = SystemState(time)
        system_state.temperature1 = float(row[idx["Package Temperature_0(C)"]])
        system_state.energy = (float(row[idx["Cumulative Processor Energy_0(mWh)"]]) +
                               float(row[idx["Cumulative DRAM Energy_0(mWh)"]]))
        system_state.cpu_frequency = float(row[idx["CPU Frequency_0(MHz)"]])
        system_state.cpu_utilization = float(row[idx["CPU Utilization(%)"]])
        if not time in system_states_by_time:
          system_states_by_time[time] = []
        system_states_by_time[time].append(system_state)
  def sum(s1, s2):
    r = SystemState(s1.time)
    r.temperature1 = s1.temperature1 + s2.temperature1
    r.energy = s1.energy + s2.energy
    r.cpu_frequency = s1.cpu_frequency + s2.cpu_frequency
    r.cpu_utilization = s1.cpu_utilization + s2.cpu_utilization
    return r
  def normalize(s, n):
    r = SystemState(s.time)
    r.temperature1 = s.temperature1  / n
    r.energy = s.energy / n
    r.cpu_frequency = s.cpu_frequency / n
    r.cpu_utilization = s.cpu_utilization / n
    return r

  for time, system_states in system_states_by_time.iteritems():
    system_state_by_time[time] = normalize(reduce(sum, system_states), len(system_states))

def parse_fan_speed_log(filename, system_state_by_time):
  fan_speed_regexp = re.compile("Fan 0.* at ([0-9.]+) RPM.*\\(([0-9.]+).\\)")
  system_states_by_time = {}
  with open(filename) as f:
    lines = f.readlines()
  i = 0
  prev_time = None
  while i + 2 < len(lines):
    time = parse_time(lines[i].rstrip())
    fan_speed_match = fan_speed_regexp.search(lines[i + 2])
    assert(fan_speed_match)
    fan_speed_rpm = float(fan_speed_match.group(1))
    fan_speed_pct = float(fan_speed_match.group(2))
    if time in system_state_by_time:
      system_state_by_time[time].fan_speed_rpm = fan_speed_rpm
      system_state_by_time[time].fan_speed_pct = fan_speed_pct
    while prev_time and prev_time + 1 < time:
      prev_time = prev_time + 1
      if prev_time in system_state_by_time:
        system_state_by_time[prev_time].fan_speed_rpm = fan_speed_rpm
        system_state_by_time[prev_time].fan_speed_pct = fan_speed_pct
    prev_time = time
    i = i + 4

def parse_temperature_log(filename, system_state_by_time):
  temperature_regexp = re.compile("([0-9.]+) .*C")
  system_states_by_time = {}
  with open(filename) as f:
    lines = f.readlines()
  i = 0
  prev_time = None
  while i + 2 < len(lines):
    time = parse_time(lines[i].rstrip())
    temperature_match = temperature_regexp.search(lines[i + 1])
    assert(temperature_match)
    temperature = float(temperature_match.group(1))
    if time in system_state_by_time:
      system_state_by_time[time].temperature2 = temperature
    while prev_time and prev_time + 1 < time:
      prev_time = prev_time + 1
      if prev_time in system_state_by_time:
        system_state_by_time[prev_time].temperature2 = temperature
    prev_time = time
    i = i + 2

def parse_v8_log(filename, gc_events):
  time_regexp = re.compile("Time (\\d\\d:\\d\\d:\\d\\d)")
  gc_id_regexp = re.compile("GC #(\\d+)")
  pause_regexp = re.compile("pause=([0-9.]+).*mark=([0-9.]+).*background.mark=([0-9.]+).*total_size_after=([0-9]+)")
  with open(filename) as f:
    lines = f.readlines()
  gc_event = None
  expected_gc_id = 1
  for line in lines:
    time_match =  time_regexp.search(line)
    if (time_match):
      assert(gc_event is None)
      gc_event = GCEvent(parse_time(time_match.group(1)))
    gc_id_match = gc_id_regexp.search(line)
    if (gc_id_match):
      assert(expected_gc_id == float(gc_id_match.group(1)))
      gc_event.id = expected_gc_id
    pause_regexp_match = pause_regexp.search(line)
    if (pause_regexp_match):
      gc_event.pause = float(pause_regexp_match.group(1))
      gc_event.main_mark = float(pause_regexp_match.group(2))
      gc_event.background_mark = float(pause_regexp_match.group(3))
      gc_event.heap_size = float(pause_regexp_match.group(4))
      gc_events.append(gc_event)
      gc_event = None
      expected_gc_id = expected_gc_id + 1

def report(number_of_tasks, system_state_by_time, gc_events):
  if number_of_tasks == 0:
    print("GC #\tPause, ms\tMain marking time, ms\tTotal marking time, ms\t"
          "Total marking speed, byte/ms\tCPU frequency, MHz\tCPU utilization, %\t"
          "Fan speed, %,\tFan speed, rpm\tTemperature 1, C\tTemperature 2, C\t"
          "Power consumption, mWh\tTime, s")
  header = ["GC #"] + [("%s" % number_of_tasks) for i in xrange(12)]
  print("\t".join(header))
  rows = []
  initial_energy = None
  initial_time = None
  for gc_event in gc_events:
    time = gc_event.time
    system_state = system_state_by_time.get(time, SystemState(time))
    if initial_energy is None:
      initial_energy = system_state_by_time[time - 1].energy
      initial_time = time
    cols = []
    cols.append(gc_event.id)
    cols.append(gc_event.pause)
    cols.append(gc_event.main_mark)
    cols.append(gc_event.mark())
    cols.append(gc_event.marking_speed())
    cols.append(system_state.cpu_frequency)
    cols.append(system_state.cpu_utilization)
    cols.append(system_state.fan_speed_pct)
    cols.append(system_state.fan_speed_rpm)
    cols.append(system_state.temperature1)
    cols.append(system_state.temperature2)
    cols.append(system_state.energy - initial_energy)
    cols.append(time - initial_time)
    print("\t".join([str(c) for c in cols]))

system_state_by_time = {}
gc_events = []
num_tasks = int(sys.argv[1])
v8_log = sys.argv[2]
if len(sys.argv) >= 4:
  parse_intel_power_gadget_log(sys.argv[3], system_state_by_time)
  if len(sys.argv) >= 5:
    assert(len(sys.argv) == 6)
    parse_fan_speed_log(sys.argv[4], system_state_by_time)
    parse_temperature_log(sys.argv[5], system_state_by_time)
parse_v8_log(v8_log, gc_events)
report(num_tasks, system_state_by_time, gc_events)
