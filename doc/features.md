# Helio feature checklist

Helio aims to be a small, statically typed language for native command-line
programs and learning how compilers work. A good test of that scope is a
multi-file program that reads input, validates it, processes it in bounded
memory, and reports results or errors.

Checked items are implemented. Unchecked items describe the remaining scope
in suggested implementation order.

## Language core

- [x] Signed 64-bit `int`, double-precision `float`, `bool`, byte `string`, and
  `void`, with explicit types and local type inference.
- [x] Lexical scopes, immutable `val`, mutable `var`, and shadowing.
- [x] Arithmetic, comparisons, and short-circuit boolean operators. Integer
  arithmetic traps on overflow and division by zero.
- [x] `if` as a statement or expression, condition and range `for` loops,
  `break`, and `continue`.
- [x] Functions with recursion, explicit and final-expression returns, named
  arguments, and constant defaults. Programs start at `main`.
- [x] Value structs and fixed-size arrays with checked indexing and `.len` on
  arrays, plus compile-time-specialized `[T]` function parameters for calls
  with different fixed lengths.
- [x] String concatenation, comparison, and interpolation of primitive values.
- [x] Line comments and multiline block comments.

## Memory and standard library

- [x] Lexical arenas with deterministic teardown and runtime-sized buffers.
- [x] Move-only `owned[T]`, bounds-checked read-only `view[T]`, and compile-time
  checks for moves and arena escapes.
- [x] Caller-provided arena capabilities and explicit `in arena_parameter`
  provenance contracts for arena-backed function returns.
- [x] Reusable `owned[buffer]` byte/text buffers with checked byte pushes,
  arena-local growth, clear-and-reuse, and immutable copied string results.
- [x] Standard input/output/error, command-line arguments, exit status,
  whole-file I/O, and line-oriented streaming files.
- [x] `import math;` with basic integer helpers, floating-point math, and the
  constants `PI` and `E`.
- [x] File-relative user modules with `pub func`/`pub struct` exports and
  qualified access.

## Compiler and tooling

- [x] Native builds through C99 with `build`, `run`, `emit-c`, and `--version`.
- [x] Source-span diagnostics with caret underlines for frontend errors.
- [x] Stage 0 → 1 → 2 bootstrap checks for generated C, diagnostics, and native
  behavior. The hosted compiler still uses C for internal storage, parts of
  C emission, and OS services.
- [x] Runnable examples, a regression suite, and VS Code syntax highlighting.

## Additional features and planned work

- [x] **Recoverable errors.** Use `option[T]` and `result[T, E]` with exhaustive
  `match` for fallible operations.
- [x] **Text and parsing.** Byte length, checked byte access and slicing, and
  fallible integer and float parsing through `option[T]` and exhaustive `match`.
- [x] **Fallible early return.** Postfix `?` propagates `none` or a compatible
  `err`; `? else return value` supplies an explicit failure return. This is
  structured control flow, not stack-unwinding exceptions.
- [x] **Standard streams.** `read_line()` reads stdin line by line as
  `option[string]`; `print`/`println` write stdout and `eprint`/`eprintln`
  write stderr.
- [x] **Streaming files.** Open binary files for line-by-line reads or
  incremental writes, then close them explicitly.
- [x] **Nested arena relocation.** `relocate(inner, outer)` promotes an active
  inner lexical arena into its direct enclosing owner without copying;
  existing handles, views, and growable buffers remain valid. The source arena
  is consumed and its teardown responsibility transfers to the destination.
- [ ] **First-class transferable arena owners.** Permit an arena owner to be
  stored, passed, and returned independently of a lexical arena block. This
  still requires a distinct owner-handle type and out-of-order-safe teardown.
- [ ] **Scoped temporary text.** Provide a way to build text whose storage is
  reclaimed at scope exit. Concatenation and interpolation currently retain
  their allocations until the program exits.
- [ ] **Numeric utilities.** Add explicit `int`/`float` conversions with documented
  range and rounding behavior, plus bitwise operations and shifts on integers.

See the canonical [language reference](reference/README.md),
[cookbook](cookbook/README.md), and [example index](examples/README.md)
for current syntax, behavior, and runnable examples.
