# `helio emit-c`

```text
helio emit-c file.hlo
```

Type-checks a program and writes generated C99 to stdout without invoking a C
compiler. Compile output independently with C99 headers from `runtime/` and
link `-lm` when using C math functions.

## Example

Redirect the generated source for the [greeting](../../examples/basics/hello_world.hlo) to a file for inspection. This replaces `hello.c`.

```sh
./helio emit-c doc/examples/basics/hello_world.hlo > hello.c
```
