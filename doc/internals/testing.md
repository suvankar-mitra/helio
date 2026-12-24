# Testing, benchmarks, and CI

`tests/suite.sh` is the main end-to-end regression harness. It compiles fixtures, checks stdout and exit status, verifies strict standalone emitted C, exercises runtime traps, and compares exact span diagnostics for invalid programs. It also runs documented examples and cookbook recipes. Its optional corpus directory lets bootstrap compare generated fixture C and diagnostics, not only final test counts.

`tests/docs.sh` checks that canonical reference pages exist and that repository-relative Markdown links resolve, excluding fenced code. `make test` builds Stage 1, runs the suite, then runs the docs check. `make bootstrap-check` runs the Stage 0–2 parity oracle. CI (`.github/workflows/ci.yml`) runs these on Ubuntu/GCC, then strictly builds/runs emitted math C and invokes `benchmarks/run.sh`.

Benchmarks are intentionally separate from correctness: `benchmarks/run.sh` builds/runs Fibonacci, array-update, and Mandelbrot examples and uses `benchmarks/timer.c`; methodology is in [the benchmark README](../../benchmarks/README.md). They do not replace regression tests or sanitizers. The current CI does not run sanitizers; do not claim sanitizer coverage without adding it to an executed workflow.

For a change, add a minimal positive test and, where relevant, a negative diagnostic or runtime-trap test. Run `make test`, `make bootstrap-check` for compiler-affecting work, and inspect the diff for generated artifacts. Keep shell tooling POSIX and avoid Python/JavaScript/TypeScript tooling.
