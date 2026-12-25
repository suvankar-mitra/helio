# `cos` (`math`)

`cos(x: float) -> float`

Returns the cosine of an angle in radians through C99 `math.h`. Precision and
special-value behaviour follow the platform library.

## Example

A half turn is π radians. This prints `-1`.

```helio
import math;

func main() {
    println(cos(PI));
}
```

[Complete example](../../examples/math/float_math_and_constants.hlo)
