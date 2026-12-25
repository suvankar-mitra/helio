# `gcd` (`math`)

`gcd(a: int, b: int) -> int`

Returns the nonnegative greatest common divisor. `gcd(0, 0)` is zero; signs do
not affect the result. A result that cannot fit in `int` traps.

## Example

The largest equal group size that divides both counts is six. This prints `6`.

```helio
import math;

func main() {
    println(gcd(18, 24));
}
```

[Complete example](../../examples/math/integer_math_helpers.hlo)
