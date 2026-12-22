# 03 · Math and algorithms

## Choose integer or floating-point helpers

Place `import math;` before declarations. It adds unqualified names to the
file's function namespace and exposes the float constants `PI` and `E`.
The current import syntax supports only `math`, which the compiler loads
from the checkout.

| Implementation | Names |
| --- | --- |
| [Helio helpers](../../stdlib/math.hlo) | `abs_int`, `min_int`, `max_int`, `clamp_int`, `gcd`, `lcm`, `isqrt`, `clamp_float` |
| C99 `math.h` via [helio_math.h](../../runtime/helio_math.h) | `fabs`, `sqrt`, `floor`, `ceil`, `round`, `sin`, `cos`, `pow` |

```helio
import math;

func main() {
    println("tiles per side: ${isqrt(50)}");
    println("gcd: ${gcd(42, 18)}, lcm: ${lcm(42, 18)}");
    println("bounded: ${clamp_float(1.25, low: 0.0, high: 1.0)}");
    println("square root: ${sqrt(81.0)}");
    println("floor: ${floor(-2.25)}, round: ${round(-2.5)}");
}
```

```text
tiles per side: 7
gcd: 6, lcm: 126
bounded: 1
square root: 9
floor: -3, round: -3
```

`isqrt` rounds down and traps on negative input. Integer helpers trap when
a result cannot fit in a signed 64-bit integer. `gcd(0, 0)` is zero, and
`lcm` returns zero if either input is zero. Give both clamps ordered bounds.

The C math functions take floats. Use a float literal as in `sqrt(81.0)`.
Helio has no implicit conversion from `int` to `float`. Trigonometric inputs
are in radians. `round` rounds halfway values away from zero. Floating-point
domain errors and edge values follow the platform's math library.
`clamp_float` uses ordinary comparisons, so it passes NaN through and
preserves a signed zero that lies within the bounds.

The Helio helpers have no libm dependency. The driver supplies `-lm`
automatically, and the emitted C includes the bridge header when math is
imported. Pass `-lm` when linking emitted C that calls the C math functions.
The available math API is shared by the seed and the hosted compiler. Run the
[integer helpers](../examples/math/integer_math_helpers.hlo) and
[floating-point math](../examples/math/float_math_and_constants.hlo) examples
to see every function.

## Check one number with trial division

[primality_by_trial_division.hlo](../examples/algorithms/primality_by_trial_division.hlo) handles values below two and
tests two separately. It rejects larger even numbers, then checks odd
divisors through `isqrt(n)`, inclusive. Every composite has a factor at or
below that bound. The integer root gives an exact limit without squaring
candidate divisors.

```sh
./helio run doc/examples/algorithms/primality_by_trial_division.hlo
```

## List primes up to a limit

[sieve_of_eratosthenes.hlo](../examples/algorithms/sieve_of_eratosthenes.hlo) allocates `limit + 1` boolean elements
in an arena so the number itself can be the index. It skips zero and one.
For each unmarked candidate through `isqrt(limit)`, it starts marking at
the candidate's square because smaller multiples have already been handled.
The inner loop checks `multiple > limit - prime` before adding `prime`
to keep each step in range. The allocation size must fit and the buffer
uses space proportional to the limit.

Once marking is complete, the sieve passes a full read-only view to its
reporting function. The demo lists ten primes through 30.

```sh
./helio run doc/examples/algorithms/sieve_of_eratosthenes.hlo
```
