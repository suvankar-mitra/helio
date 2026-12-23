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

## Write comments

Use `//` for a line comment and `/* ... */` for a block comment. Comments
explain the code without becoming executable statements. See the
[comments example](../examples/basics/line_and_block_comments.hlo).

## Practice and next steps

- Declare a product name, a quantity, a price, and a boolean using explicit types.
- Remove the annotations and check that the program still runs.
- Experiment with changing a mutable value and with integer and float division.

You can now describe and calculate individual values. Next, learn how
[control flow](02-control-flow.md) uses booleans to make decisions and how
[functions and value data](03-functions-and-data.md) combine values into arrays
and structs. The [type index](../reference/types/README.md) lists all available
type families, including those introduced in later chapters.
