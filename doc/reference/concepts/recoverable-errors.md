# Recoverable errors

Use `option[T]` for absence and `result[T, E]` for success or a reasoned
failure. Construct variants with `tag` and handle every variant with `match`.
This makes ordinary expected failures explicit in a function's type instead of
using exceptions.

An explicit `? else return` fallback follows the same [fresh owned result
rules](arenas-and-lifetimes.md#returning-fresh-owned-collections) as other
returns. An error propagated by `?` cannot carry an automatic collection
or its slice out of a function. A scoped error payload requires proof
of the declared arena association.

## Example

A failed [parse_int](../builtins/parse-int.md) gives `none`. Here the function adds a reason for the caller. Passing `"bad"` prints `expected an integer`. Passing `"0"` prints `0` because zero is a valid success.

```helio
func number(text: string) -> result[int, string] {
    match parse_int(text) {
        some(n) { return tag result[int, string].ok(n); }
        none { return tag result[int, string].err("expected an integer"); }
    }
}

func main() {
    match number("bad") {
        ok(n) { println(n); }
        err(reason) { println(reason); }
    }
}
```

[Complete example](../../examples/recoverable-errors/fallible_early_return.hlo)
