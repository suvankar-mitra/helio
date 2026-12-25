# `arena_destroy`

`arena_destroy(owner: arena_owner) -> void` consumes one positional owner
and releases its allocations immediately, including any relocated chunks.
Other arenas remain active regardless of creation order. Passing a borrowed
capability, a currently borrowed owner, or an already moved owner is a
compile-time error. [Automatic cleanup](../types/arena-owner.md) handles
owners left live at scope exit.

See the [transfer example](../../examples/memory/arena-owner.hlo).

## Example

The `arena` block borrows `pool` to allocate two elements. It prints `7`. Once the block ends, the borrow is over and you can destroy the owner.

```helio
func main() {
    val pool = arena_new();
    arena work in pool {
        val values = alloc(work, 2, 7);
        println(values[0]);
    }
    arena_destroy(pool);
}
```
