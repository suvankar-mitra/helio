# `array_push`

`array_push(array, value) -> void`

Appends one value to a growable [owned array](../types/scoped-handles.md).
Use two positional arguments. The first must name a live `var` of type
`owned[T]` created through [alloc](alloc.md). The second must have exactly
type `T`. Fixed arrays, views and opaque byte buffers cannot be resized this
way. Moving the owner while evaluating the value is an error. The checker
also rejects a value with a temporary arena origin, even in the same arena.
Automatic arrays preserve appended text beyond the producing iteration.

The value evaluates once before growth, so `array_push(xs, xs[0])` copies
the first element of a nonempty array. The operation borrows the owner,
writes to the end and increments `.len`. Indexing and slicing always check
the current length. Ordinary moves and arena lifetime rules still apply.

When full, the array grows from zero slots to one, then doubles its
[capacity](array-capacity.md), capped at the smaller of the maximum Helio
integer and the largest element count representable in native byte storage.
An unrepresentable next length or allocation failure traps. Growth copies
the live elements into the owning arena, following any relocation. Push
takes amortized constant time for a fixed element size.

A [slice](slice.md) keeps its length and backing allocation until arena
teardown. It sees writes to those slots, including reuse after a
[pop](array-pop.md). Once growth copies the elements, writes to the new
allocation no longer affect earlier slices. Old allocations remain in
the arena even without a live slice.

[Run a sensor readings example](../../examples/memory/growable_arrays.hlo).

## Example

The first push grows an empty array. Popping removes `42` but retains the slot for reuse. This prints `42`, `0` and `1` on separate lines.

```helio
func main() {
    var values = alloc(0, 0);
    array_push(values, 42);
    println(array_pop(values));
    println(values.len);
    println(array_capacity(values));
}
```
