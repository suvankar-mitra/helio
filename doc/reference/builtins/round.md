# `round` (`math`)

`round(x: float) -> float`

Returns the nearest integral-valued float, with halfway values rounded away
from zero. The result remains a `float`.

## Example

The negative tie rounds away from zero. This prints `-3`.

```helio
import math;

func main() {
    println(round(-2.5));
}
```

[Complete example](../../examples/math/float_math_and_constants.hlo)
