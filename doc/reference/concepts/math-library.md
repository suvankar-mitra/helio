# Math library

Write `import math;` before the first declaration to access the bundled
mathematical functions and the floating-point constants `PI` and `E`.
The import makes these names available in the file's namespace; local
bindings may shadow the constants.

Integer helpers and `clamp_float` are implemented in Helio in
[stdlib/math.hlo](../../../stdlib/math.hlo). The transcendental and other
floating-point functions use C99 `math.h`, including its behavior for
infinity, NaN, and signed zero. See the [builtin index](../builtins/README.md#import-math)
for individual contracts.

When linking emitted C manually, include the runtime headers and put `-lm`
after the source or object files:

```sh
./helio emit-c doc/examples/math/named_arguments_in_math.hlo > /tmp/helio-math.c
cc -std=c99 -I runtime /tmp/helio-math.c -o /tmp/helio-math -lm
```

Examples: [integer helpers](../../examples/math/integer_math_helpers.hlo),
[float functions and constants](../../examples/math/float_math_and_constants.hlo),
[named arguments and defaults](../../examples/math/named_arguments_in_math.hlo).

## Example

The import supplies both `PI` and `cos`. A half turn gives `-1`.

```helio
import math;

func main() {
    println(cos(PI));
}
```
