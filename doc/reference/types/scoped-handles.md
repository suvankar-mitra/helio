# Scoped handles

| Type | Construct using | Access and transfer |
| --- | --- | --- |
| `owned[T]` | [`alloc`](../builtins/alloc.md) | Grow with [array_push](../builtins/array-push.md) and shrink with [array_pop](../builtins/array-pop.md). Checked indexing and `.len`; writes through a `var` root; move-only. |
| `view[T]` | [`slice`](../builtins/slice.md) | Checked read-only indexing and `.len`; copyable alias. |
| `owned[buffer]` | [`buffer_new`](../builtins/buffer-new.md), [`buffer_with_capacity`](../builtins/buffer-with-capacity.md) | Move-only growable byte buffer accessed through buffer builtins. |
| `arena` | Active lexical arena or forwarded capability parameter | Allocation access, without taking ownership of the arena. |

The element type `T` must be a non-scoped value type other than `void`.
The storage length is determined at runtime, unlike a fixed-size array.
The checker prevents a value from escaping its arena and rejects reads after
a move. Copying a view does not copy the backing elements. See
[ownership and moves](../concepts/ownership-and-moves.md) and
[views](../concepts/views.md).

The `arena` parameter type provides access to a caller's arena without
transferring its lifetime. A function can return scoped storage through
an explicit `in arena_parameter` contract. See
[arenas and lifetimes](../concepts/arenas-and-lifetimes.md) for details.

[Owner structs](structs.md#move-only-owner-structs) can transfer an associated
array, view or buffer together with its arena.

## Examples

- [Arena allocation and owned moves](../../examples/memory/arena_allocation_and_owned_moves.hlo)
- [Read-only views and subslices](../../examples/memory/read_only_views_and_subslices.hlo)
- [Reusable buffers](../../examples/memory/reusable_buffers.hlo)
