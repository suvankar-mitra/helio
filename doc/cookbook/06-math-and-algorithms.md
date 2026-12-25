# 06 · Math and algorithms

Place `import math;` before the first declaration to use the math library. It exposes Helio helpers such as `abs_int`, `gcd`, `lcm`, `isqrt`, and `clamp_int`, plus float helpers and the C99 functions `sqrt`, `floor`, `ceil`, `round`, `sin`, `cos`, and `pow`. `PI` and `E` are floats.

Helio has no implicit numeric conversion: C math functions require floats, so write `sqrt(81.0)`, not `sqrt(81)`. Integer helpers trap on overflow; `isqrt` traps on a negative value. C math edge behavior follows the platform library.

## Choose integer helpers for exact whole numbers

The math module is optional: importing it makes the library names available
in the source file. Use these integer helpers when a computation represents
whole quantities rather than fractional measurements.

| Helper | Purpose |
| --- | --- |
| `abs_int(n)` | Magnitude of an integer |
| `min_int(a, b)`, `max_int(a, b)` | Smaller or larger of two integers |
| `clamp_int(value, low, high)` | Restrict a value to a range |
| `gcd(a, b)`, `lcm(a, b)` | Greatest common divisor and least common multiple |
| `isqrt(n)` | Floor of the square root of a nonnegative integer |

```helio
import math;

func main() {
    println(abs_int(-7));
    println(min_int(7, -4));
    println(max_int(7, -4));
    println(clamp_int(26, low: 0, high: 20));
    println(gcd(42, 18));
    println(lcm(42, 18));
    println(isqrt(50));
}
```

```text
7
-4
7
20
6
126
7
```

`isqrt(50)` is `7` because 7 squared is 49 while 8 squared is 64. `gcd`
finds the largest positive divisor shared by the two nonzero inputs shown,
while `lcm` finds their smallest positive common multiple. Integer operations
can overflow even if their inputs are legal integers, and `clamp_int` expects
valid ordered bounds. The [math reference](../reference/concepts/math-library.md)
links to precise edge cases for every helper.

## Work with fractional measurements

Floating-point operations are useful for geometry, averages, and approximate
real-valued calculations. They are not interchangeable with integer math.
The `floor`, `ceil`, and `round` functions return floats, even when the
printed result looks like a whole number.

| Function or constant | Purpose |
| --- | --- |
| `fabs(x)`, `clamp_float(x, low, high)` | Magnitude and bounded float value |
| `floor(x)`, `ceil(x)`, `round(x)` | Round down, up, or to nearest (ties away from zero) |
| `sqrt(x)`, `pow(x, y)` | Square root and power |
| `sin(x)`, `cos(x)` | Trigonometric functions with angles in radians |
| `PI`, `E` | Mathematical constants of type `float` |

```helio
import math;

func main() {
    val radius = 2.0;
    val area = PI * radius * radius;
    println("area between 12 and 13: ${area > 12.0 && area < 13.0}");
    println(fabs(-2.5));
    println(clamp_float(1.25, low: 0.0, high: 1.0));
    println(floor(-2.25));
    println(ceil(-2.25));
    println(round(-2.5));
    println(sqrt(81.0));
    println(pow(2.0, 8.0));
    println(sin(0.0));
    println(cos(PI));
    println(E > 2.0 && E < 3.0);
}
```

```text
area between 12 and 13: true
2.5
1
-3
-2
-3
9
256
0
-1
true
```

Notice that rounding a negative number down is not the same as truncating
toward zero. Floating-point arithmetic is approximate and can produce special
values depending on the operation and platform. For a floating result,
choose float operands (`2.0`, not `2`) or explicitly convert an integer with
`float(value)`. Use `int(value)` to truncate a float toward zero; it traps if
the result cannot fit in `int`. Numeric text parsing in
[Chapter 04](04-io-and-errors.md) is a different operation. Bitwise integer
work uses `~`, `&`, `^`, `|`, `<<`, and `>>`; see the
[operator reference](../reference/concepts/expressions-and-operators.md).

## Pack a shipment and schedule deliveries

A shop ordered 26 boxes, has 20 in stock and needs to reserve two for
returns. Use `min_int` to cap the shipment at the available stock.
Use `max_int` to keep the shortage at zero if you have extra stock.
When both limits matter, `clamp_int` keeps a request inside a range.

```helio
import math;

func main() {
    val order = 26;
    val stock = 20;
    println(min_int(order, stock));
    println(max_int(order - stock, 0));
    println(clamp_int(order, 0, stock - 2));
    println(abs_int(stock - order));
    println(gcd(18, 24));
    println(lcm(4, 6));
    println(isqrt(stock));
}
```

```text
20
6
18
6
6
12
4
```

- Reserving two boxes leaves 18 available. `abs_int` measures the size of the discrepancy even when stock exceeds demand. It loses the sign, so use the shortage formula to decide how much to reorder.
- For lots of 18 and 24, `gcd` gives the largest equal pack size that divides both lots exactly. For deliveries every four and six days starting today, `lcm` gives the next shared delivery day.
- To display 20 boxes in a square, `isqrt` gives four per side. Five per side would need 25 boxes.

## Estimate materials for a floor

A rectangular floor measures 3 by 4 metres. Calculate the diagonal with
the Pythagorean theorem. One carton covers 2.5 square metres. The area
divided by coverage tells you how many cartons you would use if you
could buy part of a carton.

```helio
import math;

func main() {
    val width = 3.0;
    val depth = 4.0;
    println(sqrt(pow(width, 2.0) + pow(depth, 2.0)));
    val cartons = width * depth / 2.5;
    println(floor(cartons));
    println(round(cartons));
    println(ceil(cartons));
    println(fabs(width - 3.25));
    println(clamp_float(13.0 / (width * depth), 0.0, 1.0));
}
```

```text
5
4
5
5
0.25
1
```

- `pow` squares each length. `sqrt` turns the sum of squares into a length of five metres.
- Of the 4.8 cartons needed, `floor` counts four full cartons used. `round` gives a rough estimate. Buy `ceil(cartons)` so you always have enough. Try coverage of 2.9 to see where the estimate falls short.
- `fabs` measures the gap between the plan and a measured width of 3.25 metres. `clamp_float` keeps the displayed completion fraction at 1 even if someone records 13 square metres for a 12-square-metre job.

## Locate a point on a circle

For a point six units from the centre, `cos` gives the horizontal fraction
of the radius and `sin` gives the vertical fraction. Measure the angle
counterclockwise from the positive horizontal axis. Convert degrees to
radians by multiplying by `PI / 180.0`.

```helio
import math;

func main() {
    val angle = 90.0 * PI / 180.0;
    println(round(6.0 * cos(angle)));
    println(round(6.0 * sin(angle)));
}
```

```text
0
6
```

A quarter turn places the point directly above the centre. Floating-point
approximations can leave a tiny horizontal component. Round only for
display and keep the original coordinates for further calculations.

## Put the pieces together: test for primality

A prime is an integer greater than one with no positive divisors except
one and itself. Rather than dividing by every smaller number, test possible
divisors up to the integer square root. If a number has a factor larger than
its square root, it also has a factor no larger than that square root.

```helio
import math;

func is_prime(n: int) -> bool {
    if n < 2 { return false; }
    for divisor in 2..(isqrt(n) + 1) {
        if n % divisor == 0 { return false; }
    }
    true;
}

func main() {
    for number in 10..20 {
        if is_prime(number) { println(number); }
    }
}
```

```text
11
13
17
19
```

The range excludes its end, so adding one includes `isqrt(n)`. The remainder
operator tells us whether the divisor divides exactly. `return false;` stops
the helper immediately, while the final `true;` is returned only after the
loop finds no factor. This combines iteration, conditionals, early returns,
and integer arithmetic.

For many primes, an arena-backed boolean buffer is useful: the
[sieve example](../examples/algorithms/sieve_of_eratosthenes.hlo) marks
multiples as composite and prints the unmarked values. Its arena owns the
runtime-sized buffer for the duration of the computation.

Run [integer helpers](../examples/math/integer_math_helpers.hlo) and [floating-point math](../examples/math/float_math_and_constants.hlo) for the full inventory. The [primality](../examples/algorithms/primality_by_trial_division.hlo) and [sieve](../examples/algorithms/sieve_of_eratosthenes.hlo) programs combine loops, checked arithmetic, arenas, and views in complete algorithms.

## Practice

- Change the stock to 30 and compare shortage with absolute difference.
- Find a coverage where rounding to the nearest carton leaves the floor unfinished.
- Predict the coordinates for zero degrees and check them.

- Find the integer square root of 100 and 101 and compare the results.
- Use `clamp_float` to limit a fraction to the interval from 0.0 to 1.0.
- Print all primes below 100, then compare the trial division and sieve approaches.
