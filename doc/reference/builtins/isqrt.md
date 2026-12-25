# `isqrt` (`math`)

`isqrt(n: int) -> int`

Returns the floor of the nonnegative integer square root. A negative input
traps; the maximum signed input returns `3037000499`.

## Example

Three squared fits within 15, but four squared exceeds it. This prints `3`.

```helio
import math;

func main() {
    println(isqrt(15));
}
```

[Complete example](../../examples/math/integer_math_helpers.hlo)
