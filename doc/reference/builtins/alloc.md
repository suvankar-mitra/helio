# `alloc`

`alloc(arena: lexical arena name or arena parameter, count: int, initial: T) -> owned[T]`

Allocates `count` copies of `initial` in an arena. The initializer evaluates
once, even for zero elements. Negative count, excessive size, or allocation
failure traps. The result has `.len` and checked indexing; write through a
`var` handle. See [arenas](../concepts/arenas-and-lifetimes.md).

See [growable arrays](array-push.md) for resizing and slice validity.
