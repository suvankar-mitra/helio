# `arg_count`

`arg_count() -> int`

Returns native-program arguments excluding the executable name. `helio run`
passes none; build an executable to give it arguments.

## Example

Build the program with [`helio build`](../cli/build.md) and run `./demo red blue` if you named the executable `demo`. This prints `red` and `blue` on separate lines. With no arguments the loop runs zero times.

```helio
func main() {
    for i in 0..arg_count() {
        println(arg_at(i));
    }
}
```

[Complete example](../../examples/io/command_line_arguments.hlo)
