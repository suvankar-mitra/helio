# 01 · Types, variables, and expressions

Every value in Helio has a type. A type tells the compiler what a value
represents and which operations are allowed on it. Unlike a dynamically typed
language, Helio checks these rules before building a native executable.

## Meet the primitive types

Start with these five built-in types before learning about collections.

| Type | What it represents | Example |
| --- | --- | --- |
| `int` | Signed 64-bit whole number | `42`, `-7`, `0` |
| `float` | Double-precision floating-point number | `3.14`, `-0.5`, `1.25e1` |
| `bool` | A logical value, true or false | `true`, `false` |
| `string` | Immutable sequence of bytes, commonly used for text | `"Hello"`, `""` |
| `void` | No returned value; not a value to store | `func main() -> void` |

Here is a program that declares and prints one value of each usable primitive
type. The function itself returns no value.

```helio
func main() -> void {
    val quantity: int = 3;
    val price: float = 2.5;
    val available: bool = true;
    val product: string = "Notebook";

    println(quantity);
    println(price);
    println(available);
    println(product);
}
```

```text
3
2.5
true
Notebook
```

An `int` is not a `float`: `2` is an integer literal and `2.0` is a
floating-point literal. A boolean is not a number, and a string containing
digits is still text. Helio does not silently convert one type into another.
For complete representation and arithmetic rules, see
[primitive values](../reference/types/primitive-values.md).

An integer has a smallest and largest possible value. The properties
`int.min_value` and `int.max_value` let you use those bounds directly.
For example, when looking for the largest number in a nonempty collection,
you can start with the smallest integer and replace it whenever you find
a larger one. The bounds are finite, and adding one to the maximum traps.

```helio
func main() {
    val largest = int.max_value;
    val smallest = int.min_value;
    println(smallest);
    println(largest);
}
```

```text
-9223372036854775808
9223372036854775807
```

Try comparing a parsed integer against either bound. See the
[integer limit reference](../reference/types/primitive-values.md#integer-limits)
for the exact values and overflow behavior.

Floating-point numbers also have finite bounds. Use `float.min_value` for
the most negative finite value and `float.max_value` for the largest.
The minimum is negative. It is not the smallest positive floating-point value.

```helio
func main() {
    println(float.min_value < 0.0);
    println(float.max_value > 0.0 && float.min_value == -float.max_value);
}
```

```text
true
true
```

Try changing the comparisons to check each bound against zero. See the
[floating-point limit reference](../reference/types/primitive-values.md#floating-point-limits).

## Declare variables using val and var

A binding gives a value a name. Read the declaration from left to right:
`val quantity: int = 3;` introduces the name `quantity`, declares its type
as `int`, and initializes it with `3`.

- Use `val` when the binding should not change.
- Use `var` when the binding needs to change.
- Omit the type annotation when the compiler can infer it from the initializer.
  Inference is not dynamic typing: the chosen type remains fixed.

```helio
func main() {
    val name = "Helio";
    var count: int = 2;
    var ready = false;
    count += 1;
    ready = true;

    println(name);
    println(count);
    println(ready);
}
```

```text
Helio
3
true
```

Try changing the declaration of `count` to `val` and running the program:
the compiler rejects the update. Changing the assignment to `count = "three";`
also fails, because the type of `count` is still `int`. An initializer is
required for both binding forms.

See [bindings and mutability](../reference/concepts/bindings-and-mutability.md)
for the precise rules.

## Update several variables at once

When two values must change places, separate assignments lose one original
value. A tuple assignment reads every expression first, then updates the
bindings. Use `var` for names you intend to update. Use `_` for an unwanted
position; its expression still runs.

```helio
func main() {
    var (left, (right, _)) = (1, (2, 99));
    (left, (right, _)) = (right, (left, 0));
    println(left);
    println(right);
}
```

```text
2
1
```

The nested shapes on both sides match. The compiler infers `int` for `left`
and `right`, checks they are mutable during reassignment, and captures the
old values before either write. `val (a, b) = (1, 2);` also works when no
later update is needed. Try changing the RHS to `(true, (left, 0))` and
observe the type error. Then put a printing function call in the wildcard
position to confirm that it still runs. The current form handles `int`,
`float`, and `bool`; functions can also return these shapes, as the
[function lesson](03-functions-and-data.md#return-several-values) shows. Read the
[tuple assignment reference](../reference/concepts/tuple-assignment.md) for
the complete current rules and run the
[longer example](../examples/basics/tuple_assignment.hlo).

## Understand scopes

Names are visible within the block that declares them. An inner block can
introduce its own name without changing an outer binding with that name.

```helio
func main() {
    val count = 3;
    {
        val count = 1;
        println(count);
    }
    println(count);
}
```

```text
1
3
```

This matters in later chapters when we introduce function parameters and
arena lifetimes. See [scope](../reference/concepts/scope.md).

## Work with numbers and booleans

Use arithmetic to calculate values and comparisons to produce booleans.

| Purpose | Operators | Example |
| --- | --- | --- |
| Arithmetic | `+`, `-`, `*`, `/` | `2 + 3 * 4` is `14` |
| Integer remainder | `%` | `7 % 2` is `1` |
| Equality | `==`, `!=` | `3 == 3` is `true` |
| Ordering | `<`, `<=`, `>`, `>=` | `2 < 3` is `true` |
| Logic | `&&`, `||`, `!` | `true && !false` is `true` |
| Assignment | `=`, `+=`, `-=` | `count += 1;` updates a mutable binding |

```helio
func main() {
    val total = 7;
    val people = 2;
    println(total / people);
    println(total % people);
    println(7.0 / 2.0);
    println(total > people && people > 0);
}
```

```text
3
1
3.5
true
```

Integer division drops the fractional part. Use floating-point operands when
you want a fractional result. Mixing `int` and `float` directly, such as
`7 / 2.0`, is a type error, not an automatic numeric conversion.
See [expressions and operators](../reference/concepts/expressions-and-operators.md)
and the [operator example](../examples/basics/operators_and_short_circuiting.hlo)
for precedence, evaluation order, and short-circuiting.

### Static types and inference are not opposites

The compiler can work out a type without requiring you to spell it out.
`val total = 7;` is equivalent to `val total: int = 7;`, not a variable of
unknown type. A function's parameter and return annotations also tell the
compiler what is allowed at its call sites. The compiler detects incompatible
operations even inside code that would not be executed at runtime.

| Try this inside `main` | What goes wrong |
| --- | --- |
| `var count = 2; count = "two";` | The inferred type is `int`, not `string`. |
| `val amount: float = 2;` | An integer is not implicitly converted to a float. Use `2.0`. |
| `val fixed = 1; fixed = 2;` | An immutable binding cannot be updated. |
| `val answer = println(42);` | Printing returns `void`, which cannot be stored. |


## Convert between integers and floats

Seven litres shared between two containers gives 3.5 litres each. Convert
both counts before dividing. If you convert after integer division, you
have already lost the fraction.

```helio
func main() {
    val litres = 7;
    val containers = 2;
    println(float(litres) / float(containers));
    println(float(litres / containers));
    println(int(-3.9));
}
```

```text
3.5
3
-3
```

[`float`](../reference/builtins/float.md) can round large integers.
[`int`](../reference/builtins/int.md) drops the fraction toward zero.
It traps for non-finite values or results outside the integer range.
For a string like `"7"`, use [parse_int](04-io-and-errors.md#parse-whole-numbers).

## Combine flags with bitwise operators

A bit stores one yes-or-no choice. Starting on the right, the places in
a binary number have values 1, 2, 4, 8 and so on. Shifting 1 left by two
places gives 4. Give each setting its own place so that turning one on
leaves the other settings alone.

```helio
func main() {
    val sound = 1;
    val captions = 1 << 1;
    val hints = 1 << 2;
    var settings = sound | hints;
    println(settings);
    println((settings & captions) != 0);
    settings = settings ^ captions;
    settings = settings & ~sound;
    println(settings);
    println((settings & hints) >> 2);
}
```

```text
5
false
6
1
```

1. `|` combines sound and hints (1 + 4). `&` keeps only shared bits, so checking captions gives zero.
2. `^` toggles captions. `~sound` flips every bit of the sound mask, so `& ~sound` clears only sound. Captions and hints remain (2 + 4).
3. `>>` moves the selected hints bit to the rightmost place.

Use `&&` for two boolean conditions. Bitwise operators take integers.
[Shifts](../reference/concepts/expressions-and-operators.md) trap if the count
falls outside 0 through 63 or if a left shift overflows.

### Avoid unnecessary or unsafe evaluation with boolean logic

`&&` means both conditions must be true; `||` means at least one must be
true. In either case the compiler evaluates the left operand first and only
evaluates the right operand if needed. This is called *short-circuiting*.

```helio
func main() {
    val divisor = 0;
    val safe = divisor != 0 && 10 / divisor > 1;
    println(safe);
    println(divisor == 0 || 10 / divisor > 1);
    println(!safe);
}
```

```text
false
true
true
```

The division never runs because the left operand already determines the
answer. Without the guard, integer division by zero would trap. Integer
overflow also traps rather than silently wrapping; see the numeric rules in
[Chapter 06](06-math-and-algorithms.md).

## Create and format strings

Strings hold text. Use double quotes to write a literal and `+` to join
two strings. Interpolation inserts a primitive value into a string without
manually converting it to text: use `$name` for a binding and
`${expression}` for a computed value.

```helio
func main() {
    val product = "Notebook";
    val quantity = 3;
    val price = 2.5;

    println("Product: " + product);
    println("$quantity copies of $product");
    println("Total: ${price * 3.0}");
    println("\$product is literal");
    println("Bytes: ${product.len}");
}
```

```text
Product: Notebook
3 copies of Notebook
Total: 7.5
$product is literal
Bytes: 8
```

A string's contents are immutable, but a `var` binding can be assigned a
different string. String length counts bytes, not Unicode characters. For
escapes and formatting rules see
[string interpolation](../reference/concepts/string-interpolation.md).
For safe byte inspection and numeric parsing, see
[Chapter 04](04-io-and-errors.md).

### Format different kinds of values

Interpolation can turn each of the four printable primitive types into text.
Use `${...}` for arithmetic, comparisons, and other expressions (for example,
`${count + 1}`). A backslash can escape the literal dollar sign or another
backslash. Unlike a template engine, interpolation runs as part of the
compiled program and uses the actual values of its bindings.

```helio
func main() {
    val name = "Ada";
    val count = 4;
    val price = 1.5;
    val ready = true;
    println("$name: $count items at $price; ready=$ready");
    println("Total: ${count == 4} / ${price * 4.0}");
    println("Cost in dollars: \$6");
    println("C:\\data");
}
```

```text
Ada: 4 items at 1.5; ready=true
Total: true / 6
Cost in dollars: $6
C:\data
```

Arrays, structs, and arena handles are not automatically formatted; format
their individual primitive elements or fields. String equality compares byte
content (`"a" == "a"`), while ordering compares bytes (`"a" < "b"`).
Helio can reclaim a local string when its function returns. A message
interpolated directly in `println` outside loops and explicit arenas lasts
only until the function returns. For repeated assembly of text, use a reusable byte buffer
as described in [Chapter 05](05-arenas-and-ownership.md).

## Write comments

Use `//` for a line comment and `/* ... */` for a block comment. Comments
explain the code without becoming executable statements. See the
[comments example](../examples/basics/line_and_block_comments.hlo).

## Practice and next steps

- Divide 11 by 4 with and without conversion. Predict both results.
- Toggle captions twice. Check that the second toggle restores the original settings.

- Declare a product name, a quantity, a price, and a boolean using explicit types.
- Remove the annotations and check that the program still runs.
- Experiment with changing a mutable value and with integer and float division.

You can now describe and calculate individual values. Next, learn how
[control flow](02-control-flow.md) uses booleans to make decisions and how
[functions and value data](03-functions-and-data.md) combine values into arrays
and structs. The [type index](../reference/types/README.md) lists all available
type families, including those introduced in later chapters.
