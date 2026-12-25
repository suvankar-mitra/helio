# `min_int` (`math`)

`min_int(a: int, b: int) -> int`

Returns the smaller operand. Equal values return the second operand, which has
the same value.

## Example

Limit a batch to the eight items available. This prints `8`.

```helio
import math;

func main() {
    println(min_int(12, 8));
}
```

[Complete example](../../examples/math/integer_math_helpers.hlo)
