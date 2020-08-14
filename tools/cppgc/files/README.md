CppGC: C++ Garbage Collector
=============

CppGC (a.k.a. Oilpan) is an implementation of C++ garbage collector used in V8.
The library is under construction, the API is considered to be unstable.

The repository is a read-only mirror of the cppgc project hosted in V8.
It's not intended to be used for development, i.e. PRs are not accepted.
Contributions are welcomed in the original V8 repository.

### Steps to build:
1. git clone ...
2. mkdir build && cd build
3. cmake ../ -DCPPGC_ENABLE_YOUNG_GENERATION=ON && make -j
4. ./cppgc_sample

### Build and run tests:
1. make -j cppgc_unittests
2. ./cppgc_unittests
