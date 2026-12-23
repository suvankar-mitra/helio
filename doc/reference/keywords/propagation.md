# Fallible propagation: `?`

Postfix `?` unwraps a successful option or result inside a function returning
a compatible tagged type. On `none` or `err`, it returns that failure from the
current function immediately. `? else return value` supplies an explicit
fallback. It is structured control flow, not an exception.

See [fallible propagation](../concepts/fallible-propagation.md) and the
[runnable example](../../examples/recoverable-errors/fallible_early_return.hlo).
