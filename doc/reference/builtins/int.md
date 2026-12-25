# `int`

`int(value: float) -> int`

Converts a finite `float` to `int` by discarding its fractional part (rounding
toward zero). It traps with `numeric conversion out of range` for non-finite
values or values outside the signed 64-bit `int` range. There is no implicit
numeric conversion.

```helio
func main() {
    println(int(-3.9));
}
```

This prints `-3`.

To convert text such as `"42"`, use [parse_int](parse-int.md) and handle the possible `none`.

[Complete example](../../examples/basics/numeric_conversions_and_bitwise.hlo)
