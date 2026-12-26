<div align="center">
    <img src="assets/helio-icon.svg" width="64" align="absmiddle" alt="" />
    <h1>The Helio Progamming Language</h1>
</div>

[![CI](https://github.com/suvankar-mitra/helio/actions/workflows/ci.yml/badge.svg)](https://github.com/suvankar-mitra/helio/actions/workflows/ci.yml)
[![License: Apache 2.0](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](LICENSE)

Helio is a small, experimental, statically typed programming language that compiles to C99
and then to native executables. It combines Kotlin-style bindings, explicit
value semantics, structured control flow, and lexical arenas instead of a
garbage collector.

It is a hobby project exploring language design, memory management, and
bootstrapping a compiler written increasingly in its own language. It was
built primarily with AI coding agents under human direction.

```helio
func greet(name: string = "world") -> string {
    "Hello, $name!";
}

func main() {
    println(greet(name: "Helio"));
}
```

```text
Hello, Helio!
```

## Website

[https://heliolang.suvankar.cc](https://heliolang.suvankar.cc)

## Quick start

You need macOS or Linux, a POSIX shell, Git, Make, and a C compiler (Clang or
GCC). No language-specific package manager or external library installation
is required.

```sh
git clone https://github.com/suvankar-mitra/helio.git
cd helio
make
./helio --version
./helio run doc/examples/basics/hello_world.hlo
```

Save the program above as `hello.hlo` and run it with
`./helio run hello.hlo`, or build an executable:

```sh
./helio build hello.hlo -o /tmp/helio-hello
/tmp/helio-hello
./helio emit-c hello.hlo
```

`make` builds the C seed (`helio_stage0`) and then the hosted compiler
(`helio`). Set `CC=clang` or `CC=gcc` to choose a C compiler. The Helio
compiler uses the checkout's runtime and standard library, whose location
is captured at build time; rebuild if you move the checkout.

## What Helio supports

- Immutable `val`, mutable `var`, local type inference and statically typed
  functions, with named arguments and defaults.
- Value structs, fixed-size arrays, checked indexing, integer arithmetic, and
  compile-time specialization of length-independent array parameters.
- Expression-oriented conditionals, range and condition loops, and recursion.
- Nested tuple assignment and multiple returns for `int`, `float`, and `bool`.
- Strings, interpolation, and recoverable errors using `option`, `result`,
  `match`, and postfix `?`.
- Automatic storage for local, per-iteration and returned text.
- Lexical arenas, move-only `owned[T]` handles, read-only `view[T]` aliases,
  caller-provided arena capabilities, and zero-copy nested arena relocation.
- Mutable byte/text buffers, standard streams, file I/O, local source modules,
  and a small math library.

### A closer look at memory

Helio can reclaim a temporary message after each loop iteration. A function
returning a string can build it directly in storage supplied by the caller.
See [a greeting that survives an explicit block](doc/examples/memory/caller-text.hlo).

[Local arrays and byte buffers](doc/examples/memory/local-collections.hlo) can use
[iteration storage](doc/examples/memory/iteration-collections.hlo) or function
storage. Callers also provide storage for [fresh owned results](doc/examples/memory/fresh-collections.hlo).
[Arrays of strings](doc/examples/memory/collection-text.hlo) work too. Pass an arena explicitly to specify the
exact destination, as in this example.

```helio
func fill(memory: arena) -> owned[int] in memory {
    alloc(memory, 3, 14);
}

func main() {
    arena scratch {
        val values = fill(scratch);
        val window = slice(values, 0, 2);
        println(window[0]);
    }
}
```

This prints `14`. The `in memory` return contract ties the returned handle
to the caller's arena. The compiler rejects escaping arena-backed storage and
reads of moved handles. Views share the backing allocation without owning it.
See [arenas and lifetimes](doc/reference/concepts/arenas-and-lifetimes.md)
for the rules and limitations.

## Documentation

| I want to… | Start here |
| --- | --- |
| Learn the language from scratch | [The Helio Book](doc/cookbook/README.md) |
| Look up syntax or a builtin | [Language reference](doc/reference/README.md) |
| Run complete programs | [Examples](doc/examples/README.md) |
| Compare Helio with other languages | [Capability matrix](doc/language-capability-comparison.md) · [Syntax comparison](doc/syntax-comparison.md) |
| Understand the compiler | [Compiler architecture](doc/compiler.md) |
| Work on compiler internals | [Internals guide](doc/internals/README.md) · [Architecture decisions](doc/internals/decisions/README.md) |
| Set up syntax highlighting | [VS Code extension](editors/vscode-helio/README.md) |
| See what is supported or planned | [Feature checklist](doc/features.md) · [Roadmap](ROADMAP.md) |

## Bootstrap

Helio is partially self-hosted. The lexer, parser, semantic-checking decisions,
diagnostics, and parts of code generation and the CLI are implemented in Helio.
C still provides compiler storage, parts of C99 lowering, and OS services.

```text
Stage 0 (C seed)
    └── compiles compiler/*.hlo into Stage 1
          └── recompiles compiler/*.hlo into Stage 2
```

To verify the compiler locally:

```sh
make test
make bootstrap-check
sh benchmarks/run.sh
```

The bootstrap check compares compiler-generated C byte for byte and runs
the shared regression suite across all three stages, checking fixture C,
diagnostics and native behavior. Local source-module tests run with Stage 1.
See the [pass-by-pass breakdown](doc/compiler.md)
and [benchmark methodology](benchmarks/README.md).

## Status and limitations

Helio is experimental, pre-1.0 software. **Do not use it in production.**
Breaking changes and compiler bugs are expected; the project has not been
security audited.

The current compiler reports `0.2.0`. The development branch also includes
changes made after the `v0.2.0` tag; see the [release notes](CHANGELOG.md)
for that distinction. CI targets Ubuntu with GCC. macOS with Clang is tested locally.
Other POSIX systems are unverified, and native Windows is unsupported.

Helio has no package manager, garbage collector, or stack-unwinding
exceptions. Lexical arenas support nested relocation. Transferable arena
owners can travel with their data in move-only structs. Concatenated and interpolated
text built inside a lexical arena is reclaimed with that arena; outside one,
local text can be reclaimed on iteration or function exit. Callers supply
storage for ordinary returned text, including strings in copyable aggregates.
Repeated assignments to outer bindings can accumulate bytes until their
arena ends. Retained values and uncertain lifetimes can use process storage.
See the [memory roadmap](ROADMAP.md#memory-management) and
[feature checklist](doc/features.md) for future work.

## Contributing and authorship

Helio is an experiment in human-directed, AI-assisted language development.
The human maintainer defines the design, constraints, and release decisions;
AI coding agents (including Codex and Gemini) contributed primarily to the
implementation, tests, documentation, and specification iterations.

Feedback on the language design, compiler architecture, memory model, and
diagnostics is welcome. See the [contribution guide](CONTRIBUTING.md).

Licensed under the [Apache License 2.0](LICENSE).
