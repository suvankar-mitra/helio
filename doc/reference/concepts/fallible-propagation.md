# Fallible propagation

Use postfix [`?`](../keywords/propagation.md) inside a compatible option/result
function to return a failure immediately. Use `? else return value` when the
caller supplies the fallback result. See the
[runnable example](../../examples/recoverable-errors/fallible_early_return.hlo).

## Example

The `?` unwraps `some(n)` or returns `none` from `label` immediately. With `"12"` this prints `item 12`. With `"x"` the function skips the interpolation and `main` prints `invalid`.

```helio
func label(text: string) -> option[string] {
    val n = parse_int(text)?;
    tag option[string].some("item $n");
}

func main() {
    match label("12") {
        some(name) { println(name); }
        none { println("invalid"); }
    }
}
```
