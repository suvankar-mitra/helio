# `view[T]`

The type of a copyable, read-only view of arena-backed elements. It has `.len`
and checked read indexing. Construct it with `slice`; it does not keep its
arena alive and cannot be written through. See [views](../concepts/views.md).

## Example

The interval `[1, 3)` covers indices 1 and 2. Index 0 of the view refers to index 1 of the owner. Updating that slot through the owner makes this print `9`.

```helio
func main() {
    var values = alloc(3, 0);
    val tail: view[int] = slice(values, 1, 3);
    values[1] = 9;
    println(tail[0]);
}
```

[Complete example](../../examples/memory/read_only_views_and_subslices.hlo)
