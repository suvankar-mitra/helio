# `buffer_with_capacity`

`buffer_with_capacity(capacity: int) -> owned[buffer]`

`buffer_with_capacity(arena: arena, capacity: int) -> owned[buffer]`

Creates an empty byte buffer with space reserved for `capacity` bytes.
The initial length is zero. The buffer can grow beyond its initial capacity,
including when the requested capacity is zero. Negative capacity, excessive
size or allocation failure traps.

Both forms take positional arguments. Omit the arena for
[automatic storage](../types/scoped-handles.md#automatic-local-storage)
or pass a lexical arena name or arena parameter first.
See [local collections](../../examples/memory/local-collections.hlo).

## Example

Reserve eight bytes, then store two. This prints `2` for the bytes in use and `8` for the space allocated.

```helio
func main() {
    val b = buffer_with_capacity(8);
    buffer_append(b, "Hi");
    println(buffer_len(b));
    println(buffer_capacity(b));
}
```
