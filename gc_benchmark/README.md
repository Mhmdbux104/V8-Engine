
## Tools
[Intel Power Gadget](https://software.intel.com/en-us/articles/intel-power-gadget) monitors CPU frequency, power consumption, and temperature.
https://github.com/lavoiesl/osx-cpu-temp monitors fan speed and temperature. 

The temperatures shown by these two tools do not match. It seems that Intel Power Gadget reads the actual CPU temperature and osx-cpu-temp reads some sensor outside of the CPU.

## Prepare
First, start Intel Power Gadget and select `Logging > Log to File` in menu. 
Then start osx-cpu-temp:
```
# Terminal 1:
while true;  do date "+%H:%M:%S"; osx-cpu-temp -f | tee osx_cpu_temp_f.txt; sleep 1; done
# Terminal 2:
while true;  do date "+%H:%M:%S"; osx-cpu-temp | tee osx_cpu_temp_f.txt; sleep 1; done
```

## Run

Start `d8` with the following flags:

```
d8 benchmark.js --max-heap-size=3000 --initial-heap-size=3000 --min-semi-space-size=16 --expose-gc --random-seed=1 --trace-gc-verbose --trace-concurrent-marking --trace-gc-nvp --trace-gc-ignore-scavenger --concurrent-marking-tasks=$NUM_TASKS  | tee gc_$NUM_TASKS.txt
```

After setting up a large heap, d8 will stop and ask for you input to start running the benchmark. 

Before pressing `Enter`, make sure that the fan speed is around 0 RPM and temperatures are at smallest observed values.
I used an external fan to cool down the machine quickly to the following temperatures:
- Intel Power Gadget: `57.20 C`
- osx-cpu-temp: `52.0 C`

## Processing the results 

1. Close Intel Power Gadget window. This will produce a log file `PwrData_*` in `Documents` folder. Copy that file to the results folder and rename it to `intel_power_gadget.csv`.
2. Copy `osx_cpu_temp_*.txt` to the results folder.
3. Copy `gc_*.txt` to the results folder.
4. Run `parse_results.py` for each `$NUM_TASK`. For example:
```
for i in 0 1 2 3 4 5 6 7; do python parse_results.py $i gc_${i}.txt intel_power_gadget.csv osx_cpu_temp_f.txt osx_cpu_temp_t.txt >> table.txt; done
```
5. Make a copy of [this spreadsheet]().
6. Paste the contents of the `table.txt` file into the `Raw data` sheet of the spreadsheet.
