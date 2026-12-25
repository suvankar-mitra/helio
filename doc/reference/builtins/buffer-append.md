# `buffer_append`

`buffer_append(buffer: owned[buffer], text: string) -> void`

Appends every byte of `text`, including NUL bytes. It borrows the handle and
may grow storage in the same arena.

## Example

Push a single byte (`72` encodes `H`), then append a whole string. The same buffer now holds `Hello`, which the last line prints.

```helio
func main() {
    val word = buffer_new();
    buffer_push(word, 72);
    buffer_append(word, "ello");
    println(buffer_string(word));
}
```

[Complete example](../../examples/memory/reusable_buffers.hlo)
