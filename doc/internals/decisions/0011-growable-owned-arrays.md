# ADR 0011 — Growable owned arrays

**Status** Accepted

## Context

Runtime-sized collections need to grow while code can hold read-only
slices. An arena already keeps every allocation alive until teardown.
[Fixed arrays](0004-fixed-arrays-and-specialization.md) have value
semantics and a length in their type.

## Decision

Extend the runtime descriptor for `owned[T]` with capacity and an arena
pointer. Check element types at builtin calls. The compiler can then pass
an element address to a shared C99 runtime without general generics.
Mutation borrows a mutable binding. Growth allocates geometrically and
copies the live prefix. Keep slices tied to the allocation they captured.

## Consequences

Reads retain the existing bounds checks. Reallocation requires no view
registry or per-element lifetime annotations. A retained slice may see
a reused slot but cannot follow a replacement allocation. Old allocations
cost space until arena teardown. See the [public contract](../../reference/builtins/array-push.md).
