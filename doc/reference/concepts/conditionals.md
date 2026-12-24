# Conditionals

[`if`](../keywords/if.md) selects a branch using a boolean condition. It can
either control which statements execute or produce a value. An optional
[`else`](../keywords/else.md) handles the false path in a statement.

## Syntax and context

The conditional has the same basic block syntax in either context:

```text
if condition { ... }
if condition { ... } else { ... }
if condition { ... } else if condition { ... } else { ... }
```

A standalone conditional statement ends at its closing brace. It need not
have an `else`, and it does not require the branches to calculate a value or
have matching types.

An expression follows the terminator rules of its enclosing construct. In a
binding, assignment, explicit return, or final expression of a value-producing
block, the enclosing statement ends with `;`. When nested within a call or
arithmetic expression, the conditional itself does not need a separate
semicolon outside its braces. The expression at the end of each branch still
requires `;`.

```helio
func main() {
    val n = 3;
    if n > 0 { println("positive"); }
    val magnitude = if n < 0 { -n; } else { n; };
    println(if magnitude > 0 { "nonzero"; } else { "zero"; });
}
```

## Evaluation

- Each condition must have type `bool`; no implicit conversion from integers,
  strings or other types is allowed.
- The initial condition is evaluated once. If it is true, its branch runs.
  Otherwise, the next `else if` condition, if present, is evaluated once.
  Evaluation stops at the first true condition or the final `else`.
- Unselected branches are not evaluated at runtime, including their final
  expressions, function calls, allocations, and other side effects. All
  branches are still checked at compile time, even with constant conditions.
- Each branch has its own lexical scope. Local bindings do not become visible
  outside their block, but a valid final-expression result may leave the block.

## Expression type and control flow

When used as a value, the conditional must include a final `else`, including
for an `else if` chain. This applies even when a condition is a constant.
The final expression in each branch that continues execution supplies the
result. All such branch result types must match exactly; there is no numeric
promotion, implicit coercion, or conversion between unrelated types. The
shared type is the type of the conditional, and normal type checking then
applies to its enclosing expression or binding.

A block that ends without a value (including one ending in a `void` call)
does not yield a non-void value. An explicit control transfer such as `return`
may instead terminate a branch: paths that do not reach the continuation are
not required to produce a matching result. A return must still satisfy the
surrounding function's declared return type. Loop exits are only valid where
permitted by the surrounding loop. If both branches terminate, the conditional
itself does not continue execution.

For example, in the following function only the `else` path reaches the
initialization of `size`; the negative path returns from the function.

```helio
func checked_size(n: int) -> int {
    val size = if n < 0 {
        return 0;
    } else {
        n;
    };
    size;
}
```

A final conditional expression in a non-void function supplies its implicit
return value. Removing the semicolon after the outer closing brace instead
makes it a standalone conditional; unless all paths return explicitly, a
non-void function then still needs a return value.

## Arena-backed results and moves

The standard scope, arena provenance, and move checks apply to conditional
expressions. A branch cannot return a scoped handle whose allocation would
be invalid after leaving that branch. The checker tracks the origins of
continuing branches and merges ownership state conservatively: an owned
handle moved on a possible continuing path cannot be treated as definitely
available afterward. See [arenas and lifetimes](arenas-and-lifetimes.md) and
[ownership and moves](ownership-and-moves.md).

Conditional expressions are also permitted in constant default parameters
under their narrower rules: see [functions and calls](functions-and-calls.md).

## Diagnostics

| Invalid form | Diagnostic |
| --- | --- |
| `val n = if true { 1; };` | `if expression requires an else branch` |
| `val n = if true { 1; } else if false { 2; };` | `if expression requires an else branch` |
| `val n = if true { 1; } else { "one"; };` | `type mismatch: expected int, got string` |
| `val n = if true { 1; } else { println(0); };` | `type mismatch: expected int, got void` |
| `if 3 { println(1); }` | `type mismatch: expected bool, got int` |
| `val n = if true { 1 } else { 0; };` | `expected ;` |

## Examples and further reading

- [Statements and expressions](../../examples/control-flow/if_statements_and_expressions.hlo)
- [Conditional expression evaluation](../../examples/control-flow/conditional_expression_evaluation.hlo)
- [Helio Book — Control flow](../../cookbook/02-control-flow.md)
