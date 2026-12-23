# `pow` (`math`)

`pow(base: float, exponent: float) -> float`

Raises `base` to `exponent` through C99 `math.h`. Domain and overflow behavior,
including NaN and infinity, follow the platform library rather than Helio traps.
