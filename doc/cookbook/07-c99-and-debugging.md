# 07 · C99, diagnostics, and bootstrap

`helio emit-c file.hlo` type-checks a program and writes generated C99 to standard output without invoking a C compiler. `helio build` invokes the native compiler; `helio run` builds a temporary executable, runs it, and cleans it up. Generated programs include the small runtime in [`runtime/helio_rt.h`](../../runtime/helio_rt.h).

Frontend errors include a file, line, column, reason, source line, and caret underline. They occur before C compilation. To diagnose a compiler issue, reduce it to a small `.hlo` file, inspect `emit-c`, then compile its output with strict C flags:

```sh
./helio emit-c program.hlo > /tmp/program.c
cc -std=c99 -Wall -Wextra -Werror -pedantic -I runtime /tmp/program.c \
    -o /tmp/program -lm
/tmp/program
```

The `-lm` flag is needed when the source imports `math`. For native memory
diagnostics, use a C compiler wrapper that adds `-fsanitize=address` or
`-fsanitize=undefined` and run `sh tests/bootstrap.sh` with `CC` set to that
wrapper.

Helio is self-hosting: the C Stage 0 seed builds a Helio Stage 1 compiler, and Stage 1 builds Stage 2. Run `make test` for Stage 1 and `./helio bootstrap-check` (or `sh tests/bootstrap.sh`) to compare stages’ generated C, diagnostics, and native behavior. See [Getting started](00-getting-started.md) for the build sequence and [the feature checklist](../features.md) for known limits.
