# `clamp_int` (`math`)

`clamp_int(x: int, low: int, high: int) -> int`

Returns `low` when `x < low`, `high` when `x > high`, otherwise `x`. Reversed
bounds are accepted and follow that branch order, so callers should order them.

## Example

Keep a percentage between 0 and 100. This prints `100`.

```helio
import math;

func main() {
    println(clamp_int(110, 0, 100));
}
```

[Complete example](../../examples/math/integer_math_helpers.hlo)
