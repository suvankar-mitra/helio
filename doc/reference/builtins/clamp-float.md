# `clamp_float` (`math`)

`clamp_float(x: float, low: float, high: float) -> float`

Returns `low` when `x < low`, `high` when `x > high`, otherwise `x`. Reversed
bounds are not diagnosed. A NaN input passes through because comparisons fail.
