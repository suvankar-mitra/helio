# `lcm` (`math`)

`lcm(a: int, b: int) -> int`

Returns the nonnegative least common multiple. If either input is zero, it
returns zero. A result outside the signed 64-bit range traps.

## Example

Timers that tick every four and six seconds first coincide again after twelve seconds. This prints `12`.

```helio
import math;

func main() {
    println(lcm(4, 6));
}
```

[Complete example](../../examples/math/integer_math_helpers.hlo)
