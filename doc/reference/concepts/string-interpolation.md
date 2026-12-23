# String interpolation

Inside a string, `$name` inserts a binding and `${expr}` inserts an expression.
Only `int`, `float`, `bool`, and `string` may be interpolated. Use `\$` for a
literal dollar and `\\` for a literal backslash. Interpolation produces an
immutable string; format aggregates through a field or function first.

The result is runtime-owned and currently retained until process exit, even
if the expression appears inside a lexical arena. See
[scoped memory](arenas-and-lifetimes.md) for what arenas reclaim.
