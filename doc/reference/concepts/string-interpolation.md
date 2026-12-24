# String interpolation

Inside a string, `$name` inserts a binding and `${expr}` inserts an expression.
Only `int`, `float`, `bool`, and `string` may be interpolated. Use `\$` for a
literal dollar and `\\` for a literal backslash. Interpolation produces an
immutable string; format aggregates through a field or function first.

Outside a lexical arena, the result is runtime-owned and retained until process
exit. Inside an `arena` block it is immutable temporary text backed by that
arena and reclaimed at block exit. The checker rejects binding, returning, or
otherwise moving that result into a longer-lived scope; a function may return
it only with a matching `in arena_parameter` contract. See
[scoped memory](arenas-and-lifetimes.md) for ownership rules.
