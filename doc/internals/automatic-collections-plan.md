# Phase 5 — Automatic allocation for dynamic collections

**5A–5D implemented. 5E proposed.** Phases 1–4 cover [automatic text storage](automatic-memory-plan.md).
Helio selects storage for growable arrays without text-bearing elements
and for byte buffers. See the [scoped handle rules](../reference/types/scoped-handles.md)
for the current language contract.

## Source contract

[ADR 0018](decisions/0018-local-collections.md) introduces three positional forms. Omitting the arena requests compiler placement,
including inside an explicit block. Supplying it always selects that exact
capability. There is no ambient default arena.

| Automatic call | Explicit call | Result |
| --- | --- | --- |
| `alloc(count, initial)` | `alloc(m, count, initial)` | `owned[T]` inferred from the initializer |
| `buffer_new()` | `buffer_new(m)` | `owned[buffer]` |
| `buffer_with_capacity(capacity)` | `buffer_with_capacity(m, capacity)` | `owned[buffer]` |

Keep `val` and `var`, moves, borrowing builtins, bounds checks, array
capacity and slice behavior. No new collection type, implicit handle copy,
garbage collector, reference counting or public lifetime syntax. Fixed
arrays, maps and independently reclaimable heap objects are outside this phase.

The following [runnable example](../examples/memory/fresh-collections.hlo) uses fresh owned results.

```helio
func samples(n: int) -> owned[int] {
    var xs = alloc(n, 0);
    array_push(xs, 9);
    xs;
}

func main() {
    var values = samples(2);
    val first = slice(values, 0, 2);
    values[0] = 7;
    println(first[0]);
    for i in 0..2 {
        val b = buffer_with_capacity(8);
        buffer_append(b, "row $i");
        println(buffer_string(b));
    }
    println(values[2]);
}
```

The existing explicit equivalent is the regression oracle. Both the seed
and hosted compilers produced the output below for this version.

```helio
func samples(dst: arena, n: int) -> owned[int] in dst {
    var xs = alloc(dst, n, 0);
    array_push(xs, 9);
    xs;
}

func main() {
    arena fn {
        var values = samples(fn, 2);
        val first = slice(values, 0, 2);
        values[0] = 7;
        println(first[0]);
        for i in 0..2 {
            arena step {
                val b = buffer_with_capacity(step, 8);
                buffer_append(b, "row $i");
                println(buffer_string(b));
            }
        }
        println(values[2]);
    }
}
```

```text
7
row 0
row 1
9
```

Both versions print the same output. In the automatic
version the array grows in the caller's function arena, and each buffer
uses the iteration arena. The slice borrows the array's storage.

## Placement and compatibility invariants

| Allocation or use | Required destination |
| --- | --- |
| Existing explicit constructor or `in m` result | Preserve the existing arena identity and origin depth |
| Automatic owner used within one iteration | That iteration, including an allocating condition |
| Inner-loop value or slice assigned to an outer binding | The nearest enclosing iteration or function that covers the binding |
| Range bound | The enclosing scope, evaluated once |
| Fresh owner returned across one or more calls | Forward the non-null caller destination through the chain |
| Unresolved local use with no possible function escape | Function arena |
| Escape without a provably valid destination | Reject at the source span before invoking C |

An automatic owner cannot satisfy an explicit `in m` contract by inference.
An explicit local allocation cannot become an automatic result. Keep existing
errors for wrong capabilities, leaked views, use after move, moving outer
owners in repeating loops, invalid relocation and owner-field association.
Never turn a user arena into a cleanup target for the compiler.

**Important difference from Phase 4.** Process fallback for text can pass
NULL. A dynamic owner always needs a live arena, including a zero-length
array that may grow later. Never pass NULL to a collection allocator or
promote an entire scratch arena to rescue an escaping handle.

## Implementation sequence

### 5A — Represent destinations without changing accepted programs

The seed and hosted compilers share the placement planner in
`stage0/checker.c`. The checked constructor form, lexical arena identity
and chosen destination are separate. Each expression or binding can have
several possible producers. An unknown arena alone never proves that a
collection is automatic.

`tests/placement.sh` compares the test-only placement report and generated
C across Stages 0–2. Arithmetic-only functions need no private arena.

### 5B — Local constructors and growth

[ADR 0018](decisions/0018-local-collections.md) introduced the three
short forms. The seed and hosted checkers resolve the native target before
checking positional arguments. The hosted checker records the form with
`compiler_check_automatic_collection`. The builtin signatures stay unchanged.

The emitter evaluates the count and initializer once each in source order,
including for a zero count. It passes a live arena to `h_arena_fill`,
`h_buffer_new` or `h_buffer_with_capacity`. Array and buffer growth use
the arena in the descriptor. Tests compare explicit and automatic calls,
including growth from zero capacity, moves, slices and traps.

### 5C — Infer the lifetime of owners and aliases

[ADR 0019](decisions/0019-iteration-collections.md) extended placement to
loop iterations. The planner propagates producers through assignments,
moves, block tails, conditional and match results, tagged payloads and
slices. The outermost binding that can retain an alias determines the
required lifetime, including across loop back edges. A buffer snapshot
has an independent text lifetime.

Temporary collections share iteration cleanup with text. Tests cover
false conditions, jumps, returns, propagated errors and slices retained
across growth in nested loops. See the [memory model](memory-model.md)
for the analysis and cleanup order.

### 5D — Return fresh owned arrays and buffers

[ADR 0020](decisions/0020-fresh-results.md) introduced a fresh result mode
for ordinary owned signatures without `in`. The planner checks all return
sources after specialization. A recursive group needs a path to a concrete
allocation. Incoming owners, explicit allocations and unproven cycles
cannot establish freshness.

Each fresh call is a producer in its caller. Forwarding passes the borrowed
destination through a leading C pointer. The callee returns the descriptor
before releasing its own scratch storage. Tests exercise empty results,
growth after return, early exits, named and default arguments, recursion
and caller cleanup.

### 5E — Text-bearing elements (proposed)

An array of strings stores descriptors. Growing or copying the array does
not extend the lifetime of the bytes. Include nested text in structs, fixed
arrays and active option/result payloads using `Type.contains_text`.

- Model the initializer, `array_push`, indexed writes and nested field
  writes as stores. Propagate the collection's lifetime to each string
  producer. For borrowed bytes without sufficient lifetime, copy active
  text leaves into the actual backing arena before the store. Evaluate the
  initializer once and share its immutable copy across filled slots.
- Track reads through indexing, slices and `array_pop`. If extracted bytes
  must outlive their collection, copy them into the consuming text
  destination while the source is live. Popping and overwriting slots
  cannot invalidate an earlier read. Preserve Phase 4 return copying.
- Keep existing explicit temporary-text rejections, including
  `array_push` restrictions. For operations on parameters that can receive
  either kind of owner, use the existing conservative retention path unless
  automatic provenance is proven. Never assume a handle parameter is local.

**Gate.** Push iteration-local messages into an outer array, return a
string array, extract a string through a view, and pop a value across
iteration cleanup. Verify embedded NULs, nested tags, empty strings,
mutation after growth and the unchanged explicit negative fixtures.

## Release checks

- Add paired fixtures to `tests/suite.sh`. Compare stdout, traps and evaluation
  order. Inspect emitted C for destination choice, non-null pointers and
  cleanup order. Negative tests must fail before the native compiler runs.
- Compare 1,000 and 100,000 trips of a fixed-work loop that creates, grows
  and discards an array and buffer. Measure peak live arena capacity,
  process allocations and outstanding arenas before exit cleanup. Require
  equal peak capacity, no new process storage for the workload and no live
  synthetic arenas after return. Measure retained collections separately.
  Repeated replacements in an outer arena can accumulate until it exits.
- At every gate run `make test`, `make docs-check` and `make bootstrap-check`.
  Compare compiler C, fixture C, diagnostics and behavior across Stages 0–2.
  Run focused address and undefined-behavior sanitizer builds when available.
- Record an accepted ADR before enabling the new forms. Update the constructor
  references, scoped handles, views, cookbook and lesson index, runnable
  examples, feature checklist, README, internals and changelog as each
  capability ships. No grammar or editor changes are expected.
