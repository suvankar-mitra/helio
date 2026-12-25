# `buffer_pop`

`buffer_pop(buffer: owned[buffer]) -> int`

Removes and returns the final byte as an `int` in `0..255`. It borrows the
handle. Popping an empty buffer traps.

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
