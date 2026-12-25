# `println`

`println(value: int | float | bool | string) -> void`

Writes one primitive to stdout followed by a newline, with the same formatting
and type rules as [`print`](print.md). It requires exactly one argument.

```helio
func main() {
    println(true);
}
```

This prints `true` on its own line.

[Complete example](../../examples/io/printing_to_stdout.hlo)
