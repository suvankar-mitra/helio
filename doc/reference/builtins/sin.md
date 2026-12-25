# `sin` (`math`)

`sin(x: float) -> float`

Returns the sine of an angle in radians through C99 `math.h`. Precision and
special-value behaviour follow the platform library.

## Example

A quarter turn is π/2 radians. This prints `1`.

```helio
import math;

func main() {
    println(sin(PI / 2.0));
}
```

[Complete example](../../examples/math/float_math_and_constants.hlo)
