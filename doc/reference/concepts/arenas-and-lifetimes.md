# Arenas and lifetimes

An [`arena`](../keywords/arena.md) owns dynamic allocations for one lexical
block. It frees them in bulk at block exit. The checker prevents returning or
storing a scoped value where it could outlive its arena. There is no garbage
collector and no manual per-allocation free.
