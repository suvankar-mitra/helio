# `eprint`

`eprint(value: int | float | bool | string) -> void`

Writes one primitive to stderr without a newline. Its formatting and type
rules match [`print`](print.md); stdout is untouched.

## Example

Both calls write to stderr. Together they produce one line, `warning: missing input`, leaving stdout free for program data.

```helio
func main() {
    eprint("warning: ");
    eprintln("missing input");
}
```

[Complete example](../../examples/io/standard_streams.hlo)
