# `print`

`print(value: int | float | bool | string) -> void`

Writes one primitive to stdout without a newline. Integers use signed decimal,
floats use C `%.17g`, booleans are `true`/`false`, and strings write their
exact bytes, including NUL bytes. Aggregate, scoped, and void values are
rejected.

```helio
func main() {
    print("Helio");
    println("!");
}
```

Both calls share a line, producing `Helio!`.

[Complete example](../../examples/io/printing_to_stdout.hlo)
