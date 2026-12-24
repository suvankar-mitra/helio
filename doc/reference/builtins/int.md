# `int`

`int(value: float) -> int`

Converts a finite `float` to `int` by discarding its fractional part (rounding
toward zero). It traps with `numeric conversion out of range` for non-finite
values or values outside the signed 64-bit `int` range. There is no implicit
numeric conversion.

```helio
func main() { println(int(-3.9)); }
```

This prints `-3`.
