# `alloc`

`alloc(count: int, initial: T) -> owned[T]`

`alloc(arena: arena, count: int, initial: T) -> owned[T]`

Both forms take positional arguments. Helio evaluates `count` and then
`initial` once each, even when the count is zero. It fills the array with
`count` copies of the initial value. A negative count, an excessive size
or an allocation failure traps.

The initializer determines the element type. It must be a copyable value.
Omit the arena for [automatic storage](../types/scoped-handles.md#automatic-local-storage).
If the element contains a string, even inside a struct, fixed array, option
or result, supply a lexical arena name or an arena parameter.

The result has `.len` and checked indexing. Bind it with `var` to write
elements or change the length. See [growth and slice validity](array-push.md)
and the [local collections example](../../examples/memory/local-collections.hlo).
