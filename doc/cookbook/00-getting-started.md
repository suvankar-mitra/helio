# 00 · Getting started

## Build and run

Use a POSIX system with Make and a C compiler such as Clang or GCC. Run
`make` to build the Stage 0 seed as `./helio_stage0` and the Stage 1 compiler
as `./helio`. Both report the version in [stage0/version.h](../../stage0/version.h).

```sh
make
./helio --version
./helio run examples/hello.hlo
```

[hello.hlo](../../examples/hello.hlo) uses a void entry point. The
[recursion example](../../examples/fib.hlo) and
[arrays and structs example](../../examples/arrays_and_structs.hlo) are also
runnable with `./helio run`. Use `build` when you want to keep the executable.

```sh
(
    set -eu
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    ./helio build examples/fib.hlo -o "$work/fib"
    "$work/fib"
)
```

Set `CC` to one executable name or path. The driver passes `-lm` on native
links. When compiling emitted C yourself, supply `-I runtime` and put
`-lm` after the source or objects if the program uses C math functions.
[Chapter 04](04-c99-and-debugging.md) shows a complete command. The Helio
compiler locates its runtime and standard library through the checkout path
embedded at build time, so rebuild after moving the checkout.

## Verify the bootstrap

```sh
make test
sh tests/bootstrap.sh
```

`make test` targets Stage 1. The bootstrap script builds a fresh C seed
(Stage 0), concatenates `compiler/*.hlo`, compiles that bundle with Stage 0
(Stage 1), and recompiles it with Stage 1 (Stage 2). It runs the same suite at
each stage, compares the compiler's emitted C byte for byte, and compares the
fixture C, diagnostics, and test transcripts. The script cleans its temporary
directory on exit. `./helio bootstrap-check` and `make bootstrap-check` invoke
the same script.

Stages 1 and 2 share the Helio passes and link C support. Stage 0 uses its
own C frontend and checker. See the [bootstrap pass table](../../README.md#bootstrap)
for the split.

## Check CI

[GitHub Actions status](https://github.com/suvankar-mitra/helio/actions/workflows/ci.yml)
shows the latest runs. On pushes and pull requests the
[workflow](../../.github/workflows/ci.yml) runs the Stage 1 suite, bootstrap,
standalone math link, and benchmarks on macOS with Clang and Ubuntu with GCC.
Run the sanitizer variants locally using [Chapter 04](04-c99-and-debugging.md).
