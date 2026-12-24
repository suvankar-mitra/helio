# Helio roadmap

Helio is an experimental native language for learning compiler design and
building command-line programs. The [feature checklist](doc/features.md)
tracks implementation status and priorities. The [release notes](CHANGELOG.md)
distinguish development builds from tagged releases.

## Memory management

The development branch implements [automatic text storage](doc/reference/concepts/string-interpolation.md#automatic-text-storage)
without a garbage collector or reference counting. These steps describe
the memory work independently of the language and library backlog.

| Phase | Status | What it enables |
| --- | --- | --- |
| 1. Function storage | Implemented | [Print temporary messages](doc/examples/memory/function-text.hlo) and release their bytes on function exit. |
| 2. Escape analysis | Implemented | [Use local bindings and slices](doc/examples/memory/local-text.hlo) without naming an arena. |
| 3. Iteration storage | Implemented | [Reclaim temporary text each iteration](doc/examples/memory/iteration-text.hlo) while preserving values needed by an outer scope. |
| 4. Caller storage | Implemented | [Return strings](doc/examples/memory/caller-text.hlo) and text inside copyable structs, fixed arrays, options and results. |
| 5. Dynamic collections | Proposed | Infer storage for growable arrays and byte buffers while preserving explicit arena calls. |

### Phase 5 proposal

Today `alloc`, `buffer_new` and `buffer_with_capacity` require an arena.
Returning a scoped handle requires an explicit `in` contract. The
[collection plan](doc/internals/automatic-collections-plan.md) proposes
optional arena arguments, followed by lifetime inference for moves and
slices, fresh owned returns, and safe storage of text elements. Each step
must preserve existing move checks, view validity and explicit lifetimes.

### Open questions after Phase 5

These are research directions without an approved design or delivery order.

- **Overwritten values.** Can repeated assignment reuse storage without
  invalidating slices or other aliases? Today a loop that replaces a string
  in an outer binding can accumulate bytes until the outer arena ends.
- **Ownership ergonomics.** Which read-only calls could borrow automatically
  while keeping ownership transfers visible and diagnostics predictable?
- **Independent lifetimes.** What cleanup model would support individually
  removable cache entries or external resources? Existing transferable
  arenas already support bulk cleanup. File streams still need explicit close.
- **Collection abstractions.** How should generic collections express
  allocation, element ownership and view validity across growth?

## Language and standard library direction

The [prioritized backlog](doc/features.md#remaining-work-in-priority-order)
starts with general-purpose generics, then extension functions, maps and
sets, checked C interoperability and wider standard library coverage.
The collection proposal builds on existing `owned[T]` handles and does
not require user-defined generic types.

## Bootstrap direction

Move more compiler behavior into `compiler/*.hlo` while keeping Stage 0 a
small, auditable seed. The [compiler architecture](doc/compiler.md) describes
the current division between Helio and C. Preserve deterministic C99 output,
diagnostics and native behavior across all three stages.
