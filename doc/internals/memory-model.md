# Memory model implementation

Helio uses lexical arenas, not a garbage collector. The normative rules are [arenas and lifetimes](../reference/concepts/arenas-and-lifetimes.md), [ownership and moves](../reference/concepts/ownership-and-moves.md), and [views](../reference/concepts/views.md).

`arena name { ... }` becomes an `HArena *` initialized and destroyed around its lexical block. `alloc` returns an `owned[T]` handle represented at runtime by `HView`; `slice` produces a read-only `view[T]`. The checker uses `Symbol.origin_depth`, `Symbol.arena`, and move state to reject use-after-move and values that would escape their arena. A function returning scoped data needs an `in parameter` provenance relation so the checker can tie the return to a caller-owned arena.

At runtime `HArena` owns linked allocation chunks. `h_arena_alloc` handles alignment and chunk growth; `h_arena_destroy` frees all chunks at block exit. `HView` carries base pointer, element count, and element size. Runtime indexing/slicing checks bounds; C codegen uses the owning or read-only accessor according to the checked source operation.

Important limits: only an active inner arena may be relocated into its direct
enclosing owner with `relocate`; arbitrary, sibling, and first-class owner
transfer are unsupported. Ordinary concatenated/interpolated strings use
process-lifetime allocations rather than arena-local text. There are no named
unsafe domains or an unsafe escape hatch in the current grammar/runtime; do not
document or implement one as if it already existed. Cross-function allocation
is supported only through explicit caller-provided arena parameters and checked
provenance.
