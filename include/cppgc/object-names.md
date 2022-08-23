# Enabling internal object names in heap snapshots

By default, many objects on the Oilpan heap will be labeled as "InternalNode" in
Developer Tools heap snapshots. To capture detailed symbol names for them,
follow these steps:

1. Add the following to gn args and rebuild:
`cppgc_enable_object_names = true`

2. In Developer Tools, under Settings | Experiments, check "Show option to
expose internals in heap snapshots"

3. Reload Developer Tools (there will be a button for this at the top of the
window)

4. On the Memory pane, under Select profiling type | Heap snapshot, check
"Expose internals (includes additional implementation-specific details)"

