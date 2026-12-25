# `clamp_float` (`math`)

`clamp_float(x: float, low: float, high: float) -> float`

Returns `low` when `x < low`, `high` when `x > high`, otherwise `x`. Reversed
bounds are not diagnosed. A NaN input passes through because comparisons fail.

## Example

Keep an opacity between zero and one. This prints `0`.

```helio
import math;

func main() {
    println(clamp_float(-0.25, 0.0, 1.0));
}
```

[Complete example](../../examples/math/float_math_and_constants.hlo)
