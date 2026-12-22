# Helio Cookbook

Run the commands from the repository root. Each chapter uses the language and
tooling in this checkout.

| Chapter | Recipes and reference |
| --- | --- |
| [00 · Getting started](00-getting-started.md) | Build Helio, run a program, verify the bootstrap, and check CI. |
| [01 · Basics and ergonomics](01-basics-and-ergonomics.md) | Bind values, format strings, use named arguments and defaults, and handle recoverable errors. |
| [02 · Arenas and ownership](02-arenas-and-ownership.md) | Allocate scratch buffers, move handles, and read through views. |
| [03 · Math and algorithms](03-math-and-algorithms.md) | Use integer and floating-point helpers, test primality, and sieve primes. |
| [04 · C99 and debugging](04-c99-and-debugging.md) | Inspect emitted C, run sanitizers, and isolate parity mismatches. |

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
