# `buffer_clear`

`buffer_clear(buffer: owned[buffer]) -> void`

Sets the logical length to zero while retaining allocated capacity for reuse.
It borrows the handle and does not erase or free backing storage.

## Example

Take a snapshot before reusing the storage. This prints `old` followed by `new` because clearing the buffer leaves the saved string intact.

```helio
func main() {
    val b = buffer_new();
    buffer_append(b, "old");
    val saved = buffer_string(b);
    buffer_clear(b);
    buffer_append(b, "new");
    println(saved);
    println(buffer_string(b));
}
```

[Complete example](../../examples/memory/reusable_buffers.hlo)
