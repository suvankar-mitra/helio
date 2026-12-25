# Programs and `main`

Every program defines `func main()` with no parameters. It may return `void`
or `int`: normal `void` completion returns status 0, while an integer result
becomes the native process exit status modulo 256. Use `arg_count` and
`arg_at` for executable arguments.

## Example

The greeting goes to stdout. The final integer sets the exit status to zero without printing another line.

```helio
func main() -> int {
    println("Hello, Helio!");
    0;
}
```

[Complete example](../../examples/basics/hello_world.hlo)
