# Scoped handles

`owned[T]` is a move-only handle to arena-backed mutable storage. `view[T]`
is a copyable read-only alias. The checker prevents a value from escaping its
arena and rejects reads after a move. See [ownership and moves](../concepts/ownership-and-moves.md)
and [views](../concepts/views.md).

The `arena` parameter type provides access to a caller's arena without
transferring its lifetime. A function can return scoped storage through
an explicit `in arena_parameter` contract. See
[arenas and lifetimes](../concepts/arenas-and-lifetimes.md) for details.
