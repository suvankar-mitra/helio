# `buffer_new`

`buffer_new() -> owned[buffer]`

`buffer_new(arena: arena) -> owned[buffer]`

Creates an empty growable byte buffer with zero initial capacity.
Call `buffer_new()` for [automatic storage](../types/scoped-handles.md#automatic-local-storage)
or pass a lexical arena name or arena parameter to choose the storage.
Growth uses the same arena.

Buffer operations borrow the handle. Assigning it or passing it to an
ordinary function moves it. See [local collections](../../examples/memory/local-collections.hlo).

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
