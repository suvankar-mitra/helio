# 02 · Control flow

Control flow chooses which code runs and how often it runs. Conditions must be
`bool`; Helio does not treat integers or strings as truth values. An `if` or
loop used as a standalone statement ends at its closing brace. `break` and
`continue` always take a semicolon.

## Choose with `if`

Start with a familiar use of `if`: choose whether to perform an action. Add
`else if` to test another condition, and `else` to handle the remaining case.
Each branch has its own scope. In the next example, only one of the two calls
to `println` in the first conditional runs.

An `if` can also calculate a value, rather than just choose an action. This
is called an **expression-oriented conditional**. It is one of the most useful
ways to write idiomatic Helio.

```helio
func main() {
    val temperature = 12;
    if temperature < 10 { println("cold"); } else { println("mild"); }
    val advice = if temperature < 15 { "bring a jacket"; } else { "enjoy the day"; };
    println(advice);
}
```

```text
mild
bring a jacket
```

The [if example](../examples/control-flow/if_statements_and_expressions.hlo)
also shows an `else if` chain and a value-producing conditional.

## Conditionals as expressions

### Statements versus expressions

A **statement** tells a program to do something. An **expression** calculates
a value. For example, `println(10);` performs an action, while `5 + 5` produces
the integer `10`. The result of an expression can be stored in a binding,
passed to a function, or used as part of another calculation.

Consider selecting a delivery fee. In a statement-oriented style, you might
initialize a mutable variable and then assign to it in a conditional. In an
expression-oriented style, you can calculate the fee when declaring it.

```helio
func main() {
    val order_total = 120;

    var delivery_fee = 0;
    if order_total >= 100 {
        delivery_fee = 0;
    } else {
        delivery_fee = 10;
    }

    val fee = if order_total >= 100 {
        0;
    } else {
        10;
    };

    println(delivery_fee);
    println(fee);
}
```

```text
0
0
```

Both calculations produce the same outcome, but the second does not need
mutation or an initial placeholder. `fee` is a `val`: once calculated, it
cannot accidentally be reassigned. When a conditional is deciding **what a
value should be**, prefer this style. When it is deciding **what action to
take**, a standalone `if` is often clearer.

### Branches can do real work

An `if` expression is more powerful than a simple ternary operator. Each branch
is an entire block of code, not just a single calculation. You can introduce
local variables, perform calculations, or call functions within it. The final
expression supplies the branch's result; it does not automatically print it.

```helio
func main() {
    val subtotal = 120;
    val premium = true;

    val price = if premium {
        val discount = 20;
        println("Applying discount");
        subtotal - discount;
    } else {
        println("Regular price");
        subtotal;
    };

    println("Final price: $price");
}
```

```text
Applying discount
Final price: 100
```

Notice what happens step by step:

1. The condition `premium` evaluates to `true`.
2. The first block declares `discount` and prints the message.
3. The final expression `subtotal - discount;` produces `100`.
4. That value becomes the value of the immutable binding `price`.
5. The `else` block does not execute at all.

Change `premium` to `false` and run the program again. You will see
`Regular price` and `Final price: 120`. The name `discount` is local to the
first branch; the value computed from it can be used outside through `price`.

### Choose from more than two values

An `else if` chain can also produce a value. In this example, `grade` is one
string selected from four alternatives. Conditions are tried in order, so
place the highest threshold first.

```helio
func main() {
    val score = 78;
    val grade = if score >= 90 {
        "A";
    } else if score >= 75 {
        "B";
    } else if score >= 60 {
        "C";
    } else {
        "Needs improvement";
    };

    println(grade);
}
```

```text
B
```

Try scores of `90`, `75`, `60` and `59` to explore the boundaries. The final
`else` ensures that even a score below all the thresholds produces a value.

### Nest one choice inside another

Sometimes a decision depends on a second condition. For example, a delivery
charge may depend first on whether the order total qualifies for free delivery,
then on whether the customer wants express delivery. You can nest an `if`
expression within another branch.

```helio
func main() {
    val order_total = 50;
    val express = true;

    val fee = if order_total >= 100 {
        0;
    } else {
        if express {
            15;
        } else {
            5;
        };
    };

    println(fee);
}
```

```text
15
```

The inner conditional's result becomes the result of the outer `else` branch.
If you find yourself nesting many decisions, consider giving the inner
calculation a meaningful name or moving it into a small function.

### Use a conditional anywhere you need a value

The result does not have to be stored in a binding first. You can use it as
a function argument or as part of an arithmetic expression. Parentheses make
the intended grouping especially clear in arithmetic.

```helio
func main() {
    val score = 82;
    val weekend = true;

    println(if score >= 50 { "Pass"; } else { "Fail"; });
    val total = 100 + (if weekend { 15; } else { 5; });
    println(total);
}
```

```text
Pass
115
```

Here, the conditional passed to `println` evaluates to a `string`, and the
conditional inside the addition evaluates to an `int`.

### Return a value from a function

Functions can use a final expression as their return value. Combine that
feature with an `if` expression, and a function that selects between values
can be very concise. A branch can also return early from the surrounding
function, rather than produce a value for the expression.

```helio
func max(a: int, b: int) -> int {
    if a >= b {
        a;
    } else {
        b;
    };
}

func validated_score(score: int) -> int {
    val normalized = if score < 0 {
        return 0;
    } else {
        score;
    };
    normalized;
}

func main() {
    println(max(17, 9));
    println(max(3, 8));
    println(validated_score(-4));
    println(validated_score(75));
}
```

```text
17
8
0
75
```

In `max`, the `if` expression is the entire final expression of the function.
In `validated_score`, `return 0;` exits the function immediately on the
negative path; only the other path produces a value for `normalized`. A `return`
inside a conditional always returns from the function, not just the branch.

### Common mistakes and how to fix them

The following are deliberately invalid snippets. They belong inside a function
body, but will not compile as written. The compiler reports a source location
and caret along with the error. Do not copy them into the previous programs
without fixing them first.

| Mistake | Invalid snippet | Compiler message / correction |
| --- | --- | --- |
| Missing alternative | `val n = if true { 1; };` | `if expression requires an else branch`. Add `else { 0; }`. |
| Different result types | `val n = if true { 1; } else { "one"; };` | `type mismatch: expected int, got string`. Make both results integers or both strings. |
| Action instead of value | `val n = if true { 1; } else { println(0); };` | `type mismatch: expected int, got void`. Printing does not produce an integer; add a final `0;` after printing. |
| Non-boolean condition | `if 3 { println(1); }` | `type mismatch: expected bool, got int`. Use a comparison such as `3 != 0`. |
| Missing branch semicolon | `val n = if true { 1 } else { 0; };` | `expected ;`. Write `1;` inside the block. |

One subtle point about semicolons: in `max`, removing the semicolon after the
entire conditional turns it into a standalone statement instead of a final
expression. The compiler then reports `missing return value`. Keep the final
expression's semicolon, or return explicitly.

### Practice: think in values

Try the following in separate programs before reading the worked solution.

1. **Sign label:** Given an integer, choose `"positive"`, `"negative"`, or
   `"zero"` using an `else if` expression. Test `5`, `-3`, and `0`.
2. **Ticket price:** Produce a price of `10` for a child under 12, `15` for a
   senior aged 65 or older, and `20` otherwise. Store the result in a `val`.
3. **Clamp a number:** Write a function `clamp(value: int, low: int, high: int)
   -> int` (assume `low <= high`) that returns `low` below the range, `high`
   above the range, and `value` otherwise. Use a conditional expression as its
   final result. The solution below is one approach.

```helio
func clamp(value: int, low: int, high: int) -> int {
    if value < low {
        low;
    } else if value > high {
        high;
    } else {
        value;
    };
}

func main() {
    println(clamp(-3, 0, 10));
    println(clamp(7, 0, 10));
    println(clamp(15, 0, 10));
}
```

```text
0
7
10
```

Once you are comfortable with these examples, read the canonical
[conditional expression rules](../reference/concepts/conditionals.md) for the
exact type, control-flow, evaluation, and lifetime behavior. The chapter on
[functions and data](03-functions-and-data.md) builds on this idea.

## Repeat while a condition holds

The condition form is `for condition { ... }`. Helio evaluates the condition
before each iteration. `for true` is an intentional infinite loop; use a
`break;` on a reachable path to leave it.

```helio
func main() {
    var remaining = 3;
    for remaining > 0 {
        println(remaining);
        remaining -= 1;
    }
}
```

```text
3
2
1
```

## Count through a range

Use `for name in start..end { ... }` for integers. The start is included and
the end is excluded, so `0..3` visits `0`, `1`, and `2`. The index is an
immutable `int` visible only in the body. Empty and backwards ranges run zero
times. Both bounds are evaluated once, left to right, before the first
iteration; changing a bound variable in the body does not change the loop.

```helio
func main() {
    var total = 0;
    for i in 1..5 {
        total += i;
    }
    println(total);
}
```

```text
10
```

See [half-open range loops](../examples/control-flow/half_open_range_loops.hlo)
for captured bounds and empty ranges. Helio currently has no collection
iteration form; iterate an array by range and index it.

## Skip or stop an iteration

`continue;` skips the remaining body of the nearest loop. `break;` exits that
loop entirely. Neither takes a label or a value. In nested loops they affect
only the innermost loop.

```helio
func main() {
    for i in 0..6 {
        if i % 2 == 0 { continue; }
        if i > 3 { break; }
        println(i);
    }
}
```

```text
1
3
```

The [condition-loop example](../examples/control-flow/condition_loops_and_loop_control.hlo)
combines both operations. Loops do not by themselves prove that a non-void
function returns: use a final expression or explicit `return` after the loop.
For the exact grammar and lifetime behavior on loop exits, see
[`for`](../reference/keywords/for.md),
[`break`](../reference/keywords/break.md), and
[`continue`](../reference/keywords/continue.md).

