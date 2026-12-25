# `buffer_len`

`buffer_len(buffer: owned[buffer]) -> int`

Returns the current number of bytes. It borrows the move-only handle and does
not transfer it.

## Example

Check the length before removing a byte. This prints `66` for `B`, then `1` for the remaining byte count.

```helio
func main() {
    val b = buffer_new();
    buffer_append(b, "AB");
    if buffer_len(b) > 0 {
        println(buffer_pop(b));
    }
    println(buffer_len(b));
}
```

[Complete example](../../examples/memory/reusable_buffers.hlo)
