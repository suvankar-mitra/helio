# Fallible propagation

Use postfix [`?`](../keywords/propagation.md) inside a compatible option/result
function to return a failure immediately. Use `? else return value` when the
caller supplies the fallback result. See the
[runnable example](../../examples/recoverable-errors/fallible_early_return.hlo).
