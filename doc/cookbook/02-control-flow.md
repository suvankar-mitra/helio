# 02 · Control flow

Control flow chooses which code runs and how often it runs. Conditions must be
`bool`; Helio does not treat integers or strings as truth values. An `if` or
loop used as a standalone statement ends at its closing brace. `break` and
`continue` always take a semicolon.

## Choose with `if`

Use `if` for a side effect when only one branch should run. Add `else if` for
another condition, and `else` for the remaining case. Each branch has its own
scope.

An `if` can also produce a value. In that form it needs an `else`, and every
branch that reaches the join must produce the same type. The final expression
in each branch ends in `;`, as does the whole `if` expression when it is used
in a binding or call.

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

