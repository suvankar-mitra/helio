# `ceil` (`math`)

`ceil(x: float) -> float`

Returns the least integral-valued float no smaller than `x`; it rounds toward
positive infinity. IEEE special-value behaviour follows the platform library.

## Example

Rounding upward moves a negative number toward zero. This prints `-2`.

```helio
import math;

func main() {
    println(ceil(-2.3));
}
```

[Complete example](../../examples/math/float_math_and_constants.hlo)
