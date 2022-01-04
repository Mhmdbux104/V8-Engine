# Oilpan: C++ Garbage Collection

Oilpan is an open-source garbage collection library for C++ that can be used stand-alone or in collaboration with V8's JavaScript garbage collector.
This document explores Oilpan's design and key API essentials.

## High-level summary

**Key properties**

- Trace-based garbage collection;
- Precise on-heap memory layout;
- Conservative on-stack memory layout;
- Allows for collection with and without considering stack;
- Incremental and concurrent marking;
- Incremental and concurrent sweeping;
- Non-incremental and non-concurrent compaction for selected spaces;

See the [Hello World](https://chromium.googlesource.com/v8/v8/+/main/samples/cppgc/hello-world.cc) example on how to get started using Oilpan to manage C++ code.

Oilpan follows V8's project organization, see e.g. on how we accept [contributions](https://v8.dev/docs/contribute) and [provide a stable API](https://v8.dev/docs/api).

# Oilpan design

Oilpan implements a mark-and-sweep GC.
It features thread-local garbage collection with incremental and concurrent marking and concurrent and idle-time sweeping.
It can also do compaction for a subset of objects (collection backings).

## Threading model

Oilpan assumes heaps are not shared among threads.
This allows Oilpan to run garbage collection in parallel with mutators running in other threads.
References to objects belonging to another thread's heap, must use the `CrossThreadPersistent` handle.
This is even true for on-heap to on-heap references.

Assigning to a `CrossThreadPersistent` requires a global lock, meaning it might block waiting for garbage collection to end on all other threads.

## Heap partitioning

Oilpan's heaps are partitioned into "Spaces".
The Space for an object is chosen depending on a number of criteria.

For example:
- Objects over 64KiB are allocated in a large object space
- Objects can be assigned to a dedicated custom space using a `cppgc::SpaceTrait`.
  Custom spaces can also be marked as compactable.
- Other objects are allocated in one of the normal page spaces bucketed depending on their size.

## Precise GC and conservative GC

Oilpan has two kinds of GCs:

1. Conservative GC.
A GC is called conservative when it is executed while the regular native stack is not empty.
In this case, the native stack might contain references to objects in Oilpan's heap, which should be kept alive.
The GC scans the native stack and treats the pointers discovered via the native stack as part of the root set (that is why raw pointers are used instead of handles on the native stack).
This kind of GC is considered imprecise because values on stack other than references may accidentally appear as references to on-heap object, which means these objects will be kept alive despite being in practice unreachable. 

2. Precise GC.
A precise GC is triggered at the end of an event loop.
At this point, it is guaranteed that there are no on-stack references pointing to Oilpan's heap.
This means there is no risk of confusing other value types with references.
Oilpan has precise knowledge of on-heap object layouts, and so it knows exactly where pointers lie in memory.
Oilpan can just trace from the `Persistent` handles and collect all garbage precisely.

## Atomic, Incremental and Concurrent GC

Oilpan has three modes of operation:

1. Atomic GC.
The entire GC cycle, including all its phases (e.g. see [Marking](#Marking-phase) and [Sweeping](#Sweeping-phase)), are executed one after the other in a single pause.
This mode of operation is also known as Stop-The-World (STW) GC.
This mode of operation imposes the most jank (due to a single long pause), but is overall the most efficient (e.g. no need for write barriers).

2. Incremental GC.
Garbage collection work is split up into multiple steps which are interleaved with the mutator (i.e. user code).
Each step is a small chunk of work that is executed either between tasks or, as needed, during tasks.
Using incremental GC introduces the need for write barrier that record changes to the object graphs so that no live objects are missed by the GC and accidentally reclaimed.
The incremental steps are followed by a smaller atomic pause to finalize garbage collection.
The smaller pause times, due to smaller chunks of work, helps with reducing jank.

3. Concurrent GC.
This is the most common type of GC and the default mode of operation in Blink.
And builds on top of incremental GC and offloads much of the garbage collection work away from the mutator thread and on to background threads.
Concurrent steps on background threads can often be longer than incremental steps on the mutator thread since they do not cause jank.
Using concurrent GC allows the mutator thread to spend less time on GC and more on the actual mutator.

## Marking phase

The marking phase consists of the following steps:

1. Mark all objects in the root set.

2. Mark all objects transitively reachable from the root set by calling `Trace()` methods defined on each object.

3. Clear out all weak handles to unreachable objects and run weak callbacks.

The marking phase can be executed atomically in a stop-the-world manner, in which all 3 steps are executed one after the other.

Alternatively, it can also be executed incrementally/concurrently.
With incremental/concurrent marking, step 1 is executed in a short pause after which the mutator regains control.
Step 2 is repeatedly executed in an interleaved manner with the mutator.
When the GC is ready to finalize, i.e. step 2 is (almost) finished, another short pause is triggered in which step 2 is finished and step 3 is performed.

To prevent a use-after-free from happening, it is very important to make sure that Oilpan doesn't mis-trace any edge of the object graph.
This means that all pointers except on-stack pointers must be wrapped with Oilpan's handles (i.e., Persistent<>, Member<>, WeakMember<> etc).
Raw pointers to on-heap objects have a risk of creating an edge Oilpan cannot observe and causing a use-after-free.
Raw pointers shall not be used to reference on-heap objects (except raw pointers on native stacks).

## Sweeping phase

The sweeping phase consists of the following steps:

1. Invoke pre-finalizers.
At this point, no destructors have been invoked and no memory has been reclaimed.
Pre-finalizers are allowed to touch any other on-heap objects (which may get destructed in this sweeping phase).

2. Sweeping invokes destructors of the dead (unreachable) objects and reclaims memory to be reused by future allocations

There is no guarantee of the order in which the destructors are invoked.
That's why destructors must not touch any other on-heap objects (which might have already been destructed).
If some destructor unavoidably needs to touch other on-heap objects, it will have to be converted to a pre-finalizer.
The pre-finalizer is allowed to touch other on-heap objects.

The mutator is resumed before all the destructors has run.
For example, imagine a case where X is a client of Y, and Y holds a list of clients.
If the code relies on X's destructor removing X from the list, there is a risk that Y iterates the list and calls some method of X which may touch other on-heap objects.
This causes a use-after-free.
Care must be taken to make sure that X is explicitly removed from the list before the mutator resumes its execution in a way that doesn't rely on X's destructor (e.g. a pre-finalizer).

Either way, the most important thing is that there is no guarantee of when destructors run.
Assumptions should not be made about the order and the timing of their execution.
(In general, it's dangerous to do something complicated in a destructor.)

Similar to marking, sweeping can be executed in either an atomic stop-the-world manner or incrementally/concurrently.
With incremental/concurrent sweeping, step 2 is interleaved with mutator.
Incremental/concurrent sweeping can be atomically finalized in case it is needed to trigger another GC cycle.
Even with concurrent sweeping, destructors are guaranteed to run on the thread the object has been allocated on to preserve C++ semantics.

Notes (The followings are features that shall be reserved for unusual destruction requirements):

* Weak processing runs only when the holder object of the WeakMember outlives the pointed object.
If the holder object and the pointed object die at the same time, weak processing doesn't run.
It is wrong to write code assuming that the weak processing always runs.

* Pre-finalizers are heavy because the thread needs to scan all pre-finalizers at each sweeping phase to determine which pre-finalizers should be invoked (the thread needs to invoke pre-finalizers of dead objects).
Adding pre-finalizers to frequently created objects should be avoided.
