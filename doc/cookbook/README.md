# The Helio Book

This is the reading path for Helio: begin with a runnable program, learn the
ordinary value language, then add control flow, functions, data, I/O, and
explicitly scoped memory. Each chapter explains the everyday rule first and
links to the reference when you need the complete contract. The
[language reference](../reference/README.md) is authoritative for syntax,
evaluation order, diagnostics, edge cases, and limits; this book deliberately
teaches rather than restating that specification.

Run all commands from the repository root. Every Helio program in a chapter is
standalone and is followed by its exact output; `make test` verifies them.

| Part | Chapter | What you will learn |
| --- | --- | --- |
| Start here | [00 · Getting started](00-getting-started.md) | Build, run, build executables, and understand `main`. |
| Core language | [01 · Values, text, and expressions](01-basics-and-ergonomics.md) | Types, bindings, scopes, operators, strings, and comments. |
| Core language | [02 · Control flow](02-control-flow.md) | `if`, conditional and range loops, `break`, and `continue`. |
| Core language | [03 · Functions and value data](03-functions-and-data.md) | Returns, defaults, named calls, arrays, and structs. |
| Programs | [04 · I/O and recoverable errors](04-io-and-errors.md) | Output, arguments, files, exit status, tagged outcomes, and `?` propagation. |
| Memory | [05 · Arenas, ownership, and views](05-arenas-and-ownership.md) | Runtime-sized buffers, moves, slices, and lifetimes. |
| Library | [06 · Math and algorithms](06-math-and-algorithms.md) | The math import, numeric rules, and worked algorithms. |
| Tooling | [07 · C99, diagnostics, and bootstrap](07-c99-and-debugging.md) | Generated C, errors, sanitizers, and self-hosting verification. |
| Organization | [08 · Local modules](08-local-modules.md) | Relative imports, public APIs, namespaces, and diagnostics. |

## Find an answer quickly

- **What syntax is accepted?** Read the [language reference](../reference/README.md),
  then the relevant keyword or concept page.
- **What does a builtin do?** Read the [builtin reference](../reference/builtins/README.md).
- **Want a complete program to run?** Browse the [example index](../examples/README.md).
- **Want to know what is implemented?** Check the [feature checklist](../features.md).

## How recipes are verified

Save any `helio` block as a standalone `.hlo` file and run it with
`./helio run`. When adding a recipe, follow its `helio` fence with a `text`
fence containing the exact stdout, preserving spaces and line breaks. Use
unindented triple-backtick fences. The runner labels recipes by chapter and
their order in that chapter.

`make test` extracts these pairs and uses the same checks as the runnable
examples. It verifies `build`, `run`, and standalone compilation of `emit-c`
output with strict C99 flags. Each path must exit successfully, match stdout,
and leave stderr empty. `sh tests/bootstrap.sh` runs those checks with all
three stages and compares their generated C. The
[standalone examples](../examples/README.md) have their own assertions in
[tests/suite.sh](../../tests/suite.sh).
