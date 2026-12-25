# `alloc`

`alloc(count: int, initial: T) -> owned[T]`

`alloc(arena: arena, count: int, initial: T) -> owned[T]`

Both forms take positional arguments. Helio evaluates `count` and then
`initial` once each, even when the count is zero. It fills the array with
`count` copies of the initial value. A negative count, an excessive size
or an allocation failure traps.

The initializer determines the element type. It must be a copyable value.
Omit the arena for [automatic storage](../types/scoped-handles.md#automatic-local-storage).
Automatic arrays copy string bytes into their backing storage once per
initializer, including active strings in structs, fixed arrays, options
and results. Filled slots can share these immutable bytes.

The result has `.len` and checked indexing. Bind it with `var` to write
elements or change the length. See [growth and slice validity](array-push.md)
and the [local collections example](../../examples/memory/local-collections.hlo).

## Example

The initializer `7` makes an integer array. Changing one slot leaves the other intact, so this prints `7` then `9`.

```helio
func main() {
    var values = alloc(2, 7);
    values[1] = 9;
    println(values[0]);
    println(values[1]);
}
```
