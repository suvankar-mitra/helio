# `exit_code`

`exit_code(code: int) -> void`

Terminates immediately with `code` reduced modulo 256. Later statements do
not run. It is `void`, so a call does not satisfy a non-void return path.

## Example

Running without arguments writes `missing path` to stderr and exits with status 2 before the index access.

```helio
func main() {
    if arg_count() == 0 {
        eprintln("missing path");
        exit_code(2);
    }
    println(arg_at(0));
}
```

[Complete example](../../examples/io/process_exit_status.hlo)
