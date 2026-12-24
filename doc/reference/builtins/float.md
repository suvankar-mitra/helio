# `float`

`float(value: int) -> float`

Converts an `int` to the C99 `double` used by Helio's `float` type. Very large
integers may be rounded because `double` has finite precision. There is no
implicit numeric conversion.

```helio
func main() { println(float(7) / 2.0); }
```

This prints `3.5`.
