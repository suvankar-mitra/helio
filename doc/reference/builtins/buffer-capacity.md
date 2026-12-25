# `buffer_capacity`

`buffer_capacity(buffer: owned[buffer]) -> int`

Returns currently allocated byte capacity. It borrows the handle and does not
transfer it. Capacity can grow after pushes or appends.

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

[Complete example](../../examples/memory/local-collections.hlo)
