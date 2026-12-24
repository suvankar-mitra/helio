# Memory model implementation

Helio uses lexical arenas, not a garbage collector. The normative rules are [arenas and lifetimes](../reference/concepts/arenas-and-lifetimes.md), [ownership and moves](../reference/concepts/ownership-and-moves.md), and [views](../reference/concepts/views.md).

`arena name { ... }` becomes an `HArena *` initialized and destroyed around its lexical block. `alloc` returns an `owned[T]` handle represented at runtime by `HView`; `slice` produces a read-only `view[T]`. The checker uses `Symbol.origin_depth`, `Symbol.arena`, and move state to reject use-after-move and values that would escape their arena. A function returning scoped data needs an `in parameter` provenance relation so the checker can tie the return to a caller-owned arena.

At runtime `HArena` owns linked allocation chunks. `h_arena_alloc` handles alignment and chunk growth; `h_arena_destroy` frees all chunks at block exit. `HView` carries base pointer, element count, element size, capacity and arena pointer. Runtime indexing/slicing checks bounds; C codegen uses the owning or read-only accessor according to the checked source operation.

An `arena_owner` has an independent lifetime. A borrowing block binds a
capability whose `borrow_source` points to the owner symbol. Lookup rejects
access to that symbol while the capability remains in scope. Result contracts
propagate both the caller’s arena identity and its origin depth. Only an
owned lexical arena may be consumed by `relocate`. See [ADR 0012](decisions/0012-transferable-arena-owners.md).

## Owner structs

The seed and hosted parsers record `in` on fields. Both checkers move field
initializers and use the same C validation of owner identity and projection
contexts. The C emitter clears the source owner field and tracks the
destination field for cleanup. See [ADR 0013](decisions/0013-owner-structs.md).

## Growable arrays

The seed checker and hosted `check_array_call` enforce the same rules for
mutating a named owner and reading capacity. C lowering evaluates the
pushed value into a typed temporary before passing its address and the
owner address to `h_array_push`. Pop copies into a typed result temporary.
Only the mutable owner descriptor changes. Arena forwarding redirects new
allocations after relocation. See [ADR 0011](decisions/0011-growable-owned-arrays.md).
