Original use of this small script was to evaluate results from Fuzzilli experiment where builtins coverage was introduced.
Fuzzilli outputs folder of interesting programs which together should have high code coverage.
This script takes that folder as input and outputs coverage after including each program and running it.
It can separately print coverage of builtins function (written in Torque) and the d8 binary (rest of C++ code).
Usage:
```
./main path/to/directory/of/programs/to/evaluate number_of_c++_edges path/to/d8 d8args...
```
To find out the number of c++ edges see the output of the first run script with arbitrary numbers.
Then see the first lines to find out the number from this line:
```
[COV] edge counters initialized. Shared memory: shm_id_2930301_0 with 677546 edges
```



This programs outputs for each processed file:
- its path
- number of d8 binary edges covered so far including this file
- number of builtins blocks covered so far including this file