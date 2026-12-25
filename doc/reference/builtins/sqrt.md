# `sqrt` (`math`)

`sqrt(x: float) -> float`

Returns the nonnegative square root through C99 `math.h`. Negative finite
inputs may yield NaN; special-value behaviour follows the platform library.

## Example

Use a floating input for a fractional root. This prints `1.5`.

```helio
import math;

func main() {
    println(sqrt(2.25));
}
```

[Complete example](../../examples/math/float_math_and_constants.hlo)
