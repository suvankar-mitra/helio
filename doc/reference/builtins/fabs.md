# `fabs` (`math`)

`fabs(x: float) -> float`

Returns floating-point absolute value through C99 `math.h`. It turns negative
zero into positive zero; NaN remains NaN on supported platforms.

## Example

Use this for a floating-point distance from zero. This prints `1.25`.

```helio
import math;

func main() {
    println(fabs(-1.25));
}
```

[Complete example](../../examples/math/float_math_and_constants.hlo)
