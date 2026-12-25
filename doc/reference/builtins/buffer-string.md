# `buffer_string`

`buffer_string(buffer: owned[buffer]) -> string`

Copies the current buffer bytes into an immutable runtime-owned string. The
copy remains valid after later buffer mutations and after the buffer's arena
exits. The operation borrows the handle.

The returned bytes follow the [automatic text storage rules](../concepts/string-interpolation.md#automatic-text-storage).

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
