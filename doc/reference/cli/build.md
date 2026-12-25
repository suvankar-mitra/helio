# `helio build`

```text
helio build file.hlo -o output
```

Parses, type-checks, emits C99, invokes the configured C compiler, and writes
a native executable. Frontend errors prevent C compilation.

## Example

From the repository root, build the [greeting](../../examples/basics/hello_world.hlo) and run it to print `Hello, Helio!`.

```sh
./helio build doc/examples/basics/hello_world.hlo -o hello
./hello
```
