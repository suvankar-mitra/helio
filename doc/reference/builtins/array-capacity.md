# `array_capacity`

`array_capacity(array) -> int`

Pass one positional `owned[T]` expression. The call reads the number of
allocated element slots in constant time without moving the owner. Both
`val` and `var` work. Views, byte buffers and fixed arrays are type errors.

Capacity starts at the count passed to [alloc](alloc.md), increases on
[push](array-push.md) when full and stays unchanged on [pop](array-pop.md).
Only indices in `0..array.len` are accessible, even when capacity is larger.

[Runnable example](../../examples/memory/growable_arrays.hlo).
