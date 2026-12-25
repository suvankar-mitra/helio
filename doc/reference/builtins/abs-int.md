# `abs_int` (`math`)

`abs_int(x: int) -> int`

Returns an integer magnitude. The minimum signed 64-bit value traps because
its positive magnitude cannot fit in `int`.

## Example

Measure the magnitude of a signed difference. This prints `7`.

```helio
import math;

func main() {
    println(abs_int(-7));
}
```

[Complete example](../../examples/math/integer_math_helpers.hlo)
