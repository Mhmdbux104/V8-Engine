# Benchmarks for Node.js


This folder contains benchmark runners for popular Node.js packages/tools.

We use fixed versions of the packages, otherwise we cannot compare performance
over time. Feel
free to remove or replace benchmarks if they are outdated. 

In order to run the tests, you need Node.js at $NODE. 

Run the runner like this

`./tools/run_perf.py --binary-override-path=$NODE test/benchmarks/node/uglify/Uglify.json`
 
The run.js scripts contain a bit of code to time and run the package
that we want to benchmark. 

We use a Node.js executable that was built on our Node.js integration bot. The 
integration bot builds `node` and `npm` that can be used on 
x64 Ubunutu.

### Uglify.js

You need math.js and
UglifyJS2. 

```
cd $V8 test/benchmarks/node/uglify
wget https://cdnjs.cloudflare.com/ajax/libs/mathjs/3.9.0/math.js
git clone git@github.com:fhinkel/UglifyJS2.git
cd UglifyJS2
git checkout v2.1.11
```
Run the runner like this

```
cd $V8
./tools/run_perf.py --binary-override-path=$NODE test/benchmarks/node/uglify/Uglify.json
```

We included this benchmark because of this regression:
https://github.com/nodejs/node/issues/11923.
