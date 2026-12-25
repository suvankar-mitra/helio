# `for`

Repeats a block while a condition holds or over a half-open integer range.

```text
for Expr Block
for name in Expr ".." Expr Block
```

The condition form requires `bool` and evaluates before each iteration. The
range form requires `int` bounds, evaluates them once left-to-right, and
binds an immutable `int` index for the body. Its start is included and its end
is excluded; an empty or backwards range runs zero times. Both forms require a
block. Loops do not prove a non-void function returns.
Temporary text used only by one iteration follows the
[iteration storage rules](../concepts/string-interpolation.md#iteration-storage).

```helio
func main() {
    for i in 0..3 { println(i);
    }
}
```

Use [`break`](break.md) or [`continue`](continue.md) for loop control. See the
[range-loop example](../../examples/control-flow/half_open_range_loops.hlo).
