# 06 · Math and algorithms

Place `import math;` before the first declaration to use the math library. It exposes Helio helpers such as `abs_int`, `gcd`, `lcm`, `isqrt`, and `clamp_int`, plus float helpers and the C99 functions `sqrt`, `floor`, `ceil`, `round`, `sin`, `cos`, and `pow`. `PI` and `E` are floats.

Helio has no implicit numeric conversion: C math functions require floats, so write `sqrt(81.0)`, not `sqrt(81)`. Integer helpers trap on overflow; `isqrt` traps on a negative value. C math edge behavior follows the platform library.

Run [integer helpers](../examples/math/integer_math_helpers.hlo) and [floating-point math](../examples/math/float_math_and_constants.hlo) for the full inventory. The [primality](../examples/algorithms/primality_by_trial_division.hlo) and [sieve](../examples/algorithms/sieve_of_eratosthenes.hlo) programs combine loops, checked arithmetic, arenas, and views in complete algorithms.
