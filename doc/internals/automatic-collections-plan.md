# Phase 5 — Automatic allocation for dynamic collections

**Proposed.** Phases 1–4 cover [automatic text storage](automatic-memory-plan.md).
This plan extends destination selection to Helio's existing growable arrays
and byte buffers. The [current scoped handle rules](../reference/types/scoped-handles.md)
remain authoritative until each change ships.

## Source contract

Add three positional forms. Omitting the arena requests compiler placement,
including inside an explicit block. Supplying it always selects that exact
capability. There is no ambient default arena.

| Proposed call | Existing call, unchanged | Result |
| --- | --- | --- |
| `alloc(count, initial)` | `alloc(m, count, initial)` | `owned[T]` inferred from the initializer |
| `buffer_new()` | `buffer_new(m)` | `owned[buffer]` |
| `buffer_with_capacity(capacity)` | `buffer_with_capacity(m, capacity)` | `owned[buffer]` |

Keep `val` and `var`, moves, borrowing builtins, bounds checks, array
capacity and slice behavior. No new collection type, implicit handle copy,
garbage collector, reference counting or public lifetime syntax. Fixed
arrays, maps and independently reclaimable heap objects are outside this phase.

The following is proposed Helio after 5D.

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

The two versions need equivalent observable behavior. In the proposed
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

1. Capture `make test` and `make bootstrap-check` results. Save emitted C and
   diagnostics for explicit array, buffer, slice, relocation and owner fixtures.
2. In `stage0/helio.h` separate the checked constructor form from placement.
   Record the source of the storage on expressions and bindings, including
   a set of possible producers at control-flow joins. Distinguish an inferred
   origin from the existing unknown or mixed `Symbol.arena == NULL` state.
   Keep `origin_depth` and explicit identity checks intact.
3. Generalize the private destination and cleanup flags used by
   `plan_function_text`, `TextLoop` and `text_destination`. Share one
   synthetic arena between text and collections at the same lifetime.
   Keep the text-only process fallback and the resource restrictions on
   `copy_result_text`. Never expose synthetic storage to lexical lookup,
   borrowing, owner fields or `relocate`.
4. Extend the test-only placement report with producer span, selected
   lifetime and reason. Use stable AST traversal order across stages.

**Gate.** Existing inputs have unchanged behavior, diagnostics and generated
destinations. An arithmetic-only function still emits no arena.

### 5B — Local constructors and growth

1. Resolve the function before dispatch. In `compiler/checker.hlo`
   (`check_call`, `check_memory_call`) and `stage0/checker.c` (`call`,
   `memory_call`), recognize only the three native targets at the new
   arities. Leave explicit forms on their current paths. Do not change the
   builtin's shared parameter list or insert a fake source argument.
   Add a typed checker bridge operation to record an automatic producer.
   Keep module functions, `slice` and named argument rules unchanged.
2. Check count and capacity as `int`. Reuse the current element restrictions
   and move checks. Start with buffers and copyable elements without text.
   Reject unsupported new forms explicitly until their gates pass. Preserve
   old diagnostics for incomplete explicit forms such as `alloc(m, 3)`
   when the first argument resolves to an arena.
3. In `stage0/codegen.c`, normalize both forms to a destination plus source
   operands. Today's `memory_call` dereferences three argument nodes, and
   generic buffer calls expect every declared slot to exist. Handle omitted
   arenas before either assumption. Evaluate count then initializer exactly
   once, even at zero count. Reuse `compiler/codegen_c.hlo`'s
   `emit_memory_call` and the seed equivalent with the resolved C pointer.
4. Use `h_arena_fill`, `h_buffer_new` and `h_buffer_with_capacity` in
   `runtime/helio_rt.h`. Array growth follows `HView.arena`. Buffer growth
   follows `HByteBuffer.arena`. Preserve zero-capacity growth, overflow
   traps and the old allocation behind existing views.

**Gate.** Local use, read-only borrowing, moves, mutation and growth match
explicit controls. Initially use function storage for all automatic locals.
Keep automatic returns disabled until 5D.

### 5C — Infer the lifetime of owners and aliases

1. Build producer edges from initializers and assignments through moves,
   block tails, conditionals, matches and existing permitted tagged wrappers.
   A move transfers the handle and preserves the producer. A slice or
   subslice adds an alias edge back to the same producer. Include aliases
   that remain live after a move or array growth.
2. Propagate demands backwards across all potential definitions, including
   loop back edges. Join at the shallowest required scope. Distinguish
   allocation lifetime from the legality of reading a moved binding.
   Reuse Phase 3's loop stack, range-bound handling and cleanup paths.
   Defer only inferred-origin depth decisions until solving. Explicit
   escape and move checks still run during checking.
3. Model array and buffer operations as borrows where they already borrow.
   An ordinary by-value owner argument still moves. A callee using an
   incoming owner grows it in the recorded arena and never destroys that
   arena. Require a known lifetime for any retained alias. A
   `buffer_string` snapshot copies bytes and has an independent text demand.
4. On analysis limits, widen proven local producers to function storage.
   Reject an unresolved cross-function escape with a diagnostic pointing
   to the allocation and the escaping use. Keep legacy calls unchanged.

**Gate.** A view saved from an inner loop remains valid in the outer loop.
A view taken before growth still observes its original allocation. Loops
using only temporary collections leave no live iteration storage on
fallthrough, false conditions, jumps, returns or propagated errors.

### 5D — Return fresh owned arrays and buffers

1. Reserve a distinct result mode for ordinary `owned[T]` and
   `owned[buffer]` signatures without `in`. The existing seed and hosted
   signature checks reject scoped returns early. Admit only these candidate
   signatures provisionally, then prove every reachable return is a fresh
   automatic allocation, a move from one, or a call with the same guarantee.
   Validate explicit returns, tails, branch joins and early failure paths.
2. Compute summaries before lowering any call. Resolve forward declarations,
   array specializations and recursive groups together. Require a concrete
   fresh source for recursive groups. Reject returning a parameter, borrowed
   view, mixed explicit origin or unproven cycle. Keep tagged handle returns
   and owner structs on their existing explicit paths.
3. Extend `signature` and `call` with the Phase 4 leading pointer convention.
   The destination must be non-null and borrowed. Treat each call result as
   a producer in its caller. A forwarding function passes the same pointer
   through. Keep named/default argument order, compiler bridge signatures,
   native entry points and explicit result contracts unchanged.
4. Return the moved descriptor before unwinding unrelated local storage.
   Never recursively copy its backing data, register the caller pointer for
   teardown or call a text-copy helper on the handle.

**Gate.** The example above passes. Test an empty returned array followed
by caller growth, returned buffers modified after the callee exits, distinct
scratch and result allocations, forwarding, early returns and recursion.
Check that returning an explicit local still fails and that the caller
destroys the destination exactly once.

### 5E — Text-bearing elements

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
