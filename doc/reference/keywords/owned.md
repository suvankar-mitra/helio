# `owned[T]`

The type of a move-only, arena-backed mutable handle. It is written only in a
type position and is allocated by `alloc` or buffer constructors. Binding,
assignment, argument passing, and return transfer ownership; a moved source
cannot be read. See [ownership and moves](../concepts/ownership-and-moves.md).

A mutable binding from `alloc` supports [typed array growth](../builtins/array-push.md).

A helper can return a [fresh collection](../concepts/arenas-and-lifetimes.md#returning-fresh-owned-collections)
without an arena argument. The caller receives the move-only handle.

## Example

Assignment transfers the handle to `current`. This prints `5`. Trying to read `original[0]` after the transfer is a compile-time error.

```helio
func main() {
    val original: owned[int] = alloc(2, 5);
    val current = original;
    println(current[0]);
}
```

[Complete example](../../examples/memory/arena_allocation_and_owned_moves.hlo)
