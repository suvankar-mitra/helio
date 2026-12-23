# `clamp_int` (`math`)

`clamp_int(x: int, low: int, high: int) -> int`

Returns `low` when `x < low`, `high` when `x > high`, otherwise `x`. Reversed
bounds are accepted and follow that branch order, so callers should order them.
