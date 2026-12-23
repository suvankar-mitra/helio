# Contributing to Helio

Helio is an experimental, self-hosting toy compiler. Small fixes to the
language, diagnostics, documentation, examples, tests, and tooling are all
welcome. Before proposing a larger language or runtime feature, open an issue
or discussion describing the syntax, type and memory-safety rules, generated
C99 shape, diagnostics, and test plan.

## Development setup

Use a POSIX shell, Make, and a C99 compiler (`cc`, Clang, or GCC):

```sh
make
make test
make bootstrap-check
sh benchmarks/run.sh
```

`make test` checks native execution, strict standalone C99 output, negative
diagnostics, canonical reference inventory, relative documentation links, runnable
examples, and cookbook recipes. `make bootstrap-check`
also compares Stage 0, Stage 1, and Stage 2 generated C, diagnostics, and
native behavior.

## Change expectations

- Keep Stage 0 small; place compiler behavior in `compiler/*.hlo` where the
  current language can express it.
- Preserve explicit value ownership, lexical arena lifetimes, and compile-time
  diagnostics. Do not introduce garbage collection, implicit coercions, or
  exception-based unwinding.
- Add positive and negative tests for language changes. Update the feature
  checklist, canonical language reference, examples, and cookbook when users
  need to learn a new construct.
- Keep generated C99 clean under `-Wall -Wextra -Werror -pedantic`.
- Do not commit generated binaries, temporary C files, or benchmark artifacts.

## Contributions and license

By submitting a contribution, you agree that it may be distributed under the
[Apache License 2.0](LICENSE). Keep changes focused and describe the language
or compiler behavior they alter in the pull request.

## Reporting bugs

Include the smallest reproducing `.hlo` program, `./helio --version`, the
Git commit if working from a checkout, OS and C compiler, the full command
and diagnostic, and expected versus actual behavior. If generated C is at
fault, attach relevant `emit-c` output.
