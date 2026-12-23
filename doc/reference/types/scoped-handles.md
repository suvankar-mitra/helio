# Scoped handles

`owned[T]` is a move-only handle to arena-backed mutable storage. `view[T]`
is a copyable read-only alias. The checker prevents a value from escaping its
arena and rejects reads after a move. See [ownership and moves](../concepts/ownership-and-moves.md)
and [views](../concepts/views.md).
