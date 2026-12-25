# `array_pop`

`array_pop(array) -> T`

Pass one positional argument naming a live `var` of type `owned[T]` from
[alloc](alloc.md). A view, fixed array, byte buffer, temporary or immutable
binding is a compile-time error. The operation borrows the owner, returns
the last element by value and decreases `.len` by one. Copying any active strings takes time proportional to their total byte length.
Popping an empty array traps at the call. Check `.len > 0` first.

Capacity and existing slices are unchanged. The next
[push](array-push.md) reuses the vacated slot, which can be visible to
an existing slice. [Runnable example](../../examples/memory/growable_arrays.hlo).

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
