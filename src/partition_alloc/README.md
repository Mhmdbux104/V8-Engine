# Partition Alloc Integration in V8.

Provide an interface for using Partition Alloc from V8 standalone.
It allows benchmarking scenarios that more accurately reflect behaviors inside Chrome.

## Usage

```gn
v8_enable_partition_alloc = true
```

## Rationale

Using this `support.h` file, as opposed to using `//third_party/partition_alloc`
directly offers several advantages:
- If we wanted, fetching the `//third_party/partition_alloc` dependency could be
  optional easily.
- The `V8_ENABLE_PARTITION_ALLOC` flag is not exposed to the V8 codebase, and it
  only needs to be appended to `support.cc` file.
- A separate `BUILD.gn` files avoids importing/defining PartitionAlloc GN
  variables into V8.
