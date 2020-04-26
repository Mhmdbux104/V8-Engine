# Cpuset
Use cpuset to limit the number of cores. For example, limit to 4 cores with 8
hyperthreds on 24 core machine:
```
>/dev/cpuset/benchmark# echo 0,24,1,25,2,26,3,27 > cpuset.cpus
```

# Scavenger

```
for i in 0 1 2 3 4 5 6 7 8
do
 d8 ~/v8/v8/gc_benchmark/benchmark.js --max-heap-size=3000 --initial-heap-size=3000 --min-semi-space-size=16 --expose-gc --random-seed=1 --trace-gc --trace-gc-nvp --parallel-scavenge-tasks=$i  -- young > scavenge_${NUM_CORES}_cores_${i}_tasks.txt
done
```

```
for i in 0 1 2 3 4 5 6 7 8
do
  cat scavenge_${NUM_CORES}_cores_${i}_tasks.txt |  ./tools/eval_gc_nvp.py --rank avg scavenge --no-histogram
done
```

# Marking
```
for i in 0 1 2 3 4 5 6 7 8
do
 d8 ~/v8/v8/gc_benchmark/benchmark.js --max-heap-size=3000 --initial-heap-size=3000 --min-semi-space-size=16 --expose-gc --random-seed=1 --trace-gc --trace-gc-nvp --parallel-marking-tasks=$i  > marking_${NUM_CORES}_cores_${i}_tasks.txt
done
```

```
for i in 0 1 2 3 4 5 6 7 8
do
  cat marking_${NUM_CORES}_cores_${i}_tasks.txt |  ./tools/eval_gc_nvp.py --rank avg mark --no-histogram
done
```
