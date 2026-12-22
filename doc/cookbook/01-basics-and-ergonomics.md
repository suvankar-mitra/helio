# 01 · Basics and ergonomics

## Bind values and format results

Use `val` for an immutable binding and `var` when the binding needs updates.
Helio infers local types from initializers. An explicit annotation must match
the initializer's type. Each block introduces a lexical scope, and `0..n`
excludes `n`.

```helio
func main() {
    val label = "Helio";
    val limit: int = 4;
    var total = 0;
    for i in 0..limit {
        total += i;
    }
    println("$label total: ${total}, ready: ${total > 0}");
    println("\$label \${total} \\$label");
}
```

```text
Helio total: 6, ready: true
$label ${total} \Helio
```

Use `$name` for a binding and `${expression}` for a computed value or field
access. Interpolation accepts `int`, `float`, `bool`, and `string`. For a
struct, interpolate individual fields or call a formatter that returns a
string. Use `\$` for a literal dollar and `\\` for a literal backslash.
The emitted C uses runtime string helpers. Interpolated strings can be
returned from a function and remain valid until process exit.

## Name arguments and provide defaults

```helio
func label(name: string = "world", count: int = 2 + 1) -> string {
    "$name (${count})"
}

func main() {
    println(label());
    println(label("Helio", count: 2));
    println(label(count: 5, name: "recipe"));
}
```

```text
world (3)
Helio (2)
recipe (5)
```

Put positional arguments first. Named arguments can then appear in any
order. Explicit arguments evaluate once in source order, then omitted defaults
evaluate in parameter declaration order. Builtins use positional arguments.
Duplicate or unknown names and missing required arguments are compile errors.

The checker validates default expressions at the declaration. Defaults can
use constant expressions such as arithmetic, literal aggregate access, and
expression-only conditionals. Calls and captures of parameters or local
bindings are rejected. The compiler supplies omitted arguments at the call
site because C99 has no default parameters. An evaluated default can still
trap, for example on integer division by zero.

For named and default arguments with the math module, run
[math_demo.hlo](../../examples/math_demo.hlo).
