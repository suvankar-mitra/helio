# 00 · Getting started

Helio is a statically typed language that compiles your `.hlo` source to C99
and then to a native executable. You do not need to write C to use it. This
chapter gets a program running; the next chapters explain the language it uses.

## Build and run

Use a POSIX system with Make and a C compiler such as Clang or GCC. Run
`make` to build the Stage 0 seed as `./helio_stage0` and the Stage 1 compiler
as `./helio`. Both report the version in [stage0/version.h](../../stage0/version.h).

```sh
make
./helio --version
./helio run doc/examples/basics/hello_world.hlo
```

## Program entry point

Every Helio program starts in `main`, which takes no parameters.
[hello_world.hlo](../examples/basics/hello_world.hlo) declares `func main()`. This is
equivalent to `func main() -> void` and gives exit status 0 on normal
completion. Use `func main() -> int` to return a process status. The
returned integer is reduced modulo 256. Read arguments with `arg_count()`
and `arg_at(i)` from inside the program. The [process examples](../examples/README.md#input-output-and-process-status)
show how to pass arguments and inspect the resulting exit status.

### Write your first program

Create a plain text file called `hello.hlo` and enter the following code.
The word `func` introduces a function (a named piece of code), `main` names
the starting point, and the braces enclose its body. `println` displays a
value followed by a newline; the semicolon finishes the call.

```helio
func main() {
    println("Hello, Helio!");
}
```

```text
Hello, Helio!
```

Run `./helio run hello.hlo` from the repository root. Try changing the text
inside the double quotes. To keep a native executable instead of running a
temporary one, use `./helio build hello.hlo -o ./hello` and then `./hello`.

### What does native compilation mean?

The computer does not execute the text in `hello.hlo` directly. Helio first
checks your source, translates it to C99, and asks a C compiler to produce
machine instructions for your system. The resulting executable can run
without the Helio compiler or a virtual machine. You still need a C compiler
to build a new Helio program, and native executables target their build
platform. See [Chapter 07](07-c99-and-debugging.md) to inspect the translation.

## Build a standalone executable

The [recursion example](../examples/functions/recursive_fibonacci.hlo) and
[arrays and structs example](../examples/aggregates/array_of_structs.hlo) are also
runnable with `./helio run`. Use `build` when you want to keep the executable.

```sh
(
    set -eu
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    ./helio build doc/examples/functions/recursive_fibonacci.hlo -o "$work/fib"
    "$work/fib"
)
```

Set `CC` to one executable name or path. The driver passes `-lm` on native
links. When compiling emitted C yourself, supply `-I runtime` and put
`-lm` after the source or objects if the program uses C math functions.
[Chapter 07](07-c99-and-debugging.md) shows how to inspect and compile emitted
C. The Helio
compiler locates its runtime and standard library through the checkout path
embedded at build time, so rebuild after moving the checkout.

## Split a program into local modules

Keep `main` in the root file and put reusable declarations in neighbouring
`.hlo` files. Declarations are private unless they begin with `pub`; consumers
use the imported basename as a namespace:

```sh
./helio run doc/examples/modules/main.hlo
```

Imports must be at the top of a file, begin with `./` or `../`, end in `.hlo`,
and resolve relative to the importing file. The compiler recursively checks the
reachable graph once and emits one executable—there is no runtime loader. See
[Chapter 08](08-local-modules.md) for the complete model.

## Verify the bootstrap

```sh
make test
sh tests/bootstrap.sh
```

`make test` targets Stage 1. The bootstrap script builds a fresh C seed
(Stage 0), concatenates `compiler/*.hlo`, compiles that bundle with Stage 0
(Stage 1), and recompiles it with Stage 1 (Stage 2). It runs the shared suite at
each stage (local-module tests are Stage 1 only), compares the compiler's emitted C
byte for byte, and compares the
fixture C, diagnostics, and test transcripts. The script cleans its temporary
directory on exit. `./helio bootstrap-check` and `make bootstrap-check` invoke
the same script.

Stages 1 and 2 share the Helio passes and link C support. Stage 0 uses its
own C frontend and checker. See the [bootstrap pass table](../compiler.md)
for the split.

## Check CI

[GitHub Actions status](https://github.com/suvankar-mitra/helio/actions/workflows/ci.yml)
shows the latest runs. On pushes and pull requests the
[workflow](../../.github/workflows/ci.yml) runs the Stage 1 suite, bootstrap,
standalone math link, and benchmarks on Ubuntu with GCC. macOS with Clang is tested locally.
Run the sanitizer variants locally using [Chapter 07](07-c99-and-debugging.md).
