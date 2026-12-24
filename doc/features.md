# Helio feature checklist

Helio aims to be a small, statically typed language for native command-line
programs and learning how compilers work. A good test of that scope is a
multi-file program that reads input, validates it, processes it in bounded
memory, and reports results or errors.

Checked items are implemented. The remaining work is listed separately in
priority order, with the highest-priority feature first.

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

## Additional implemented features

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

## Remaining work in priority order

Work through these milestones in order, completing focused regression tests,
documentation and bootstrap verification for each applicable change before
moving on. Priorities may be revised when implementation dependencies emerge.

- [x] **1. Numeric utilities.** Explicit `int`/`float` conversions define
  range and rounding behavior; integer bitwise operations and shifts have
  defined semantics while preserving strict typing and checked arithmetic.
- [x] **2. Scoped temporary text.** Concatenation and interpolation within a
  lexical `arena` allocate immutable temporary text in that arena. The checker
  tracks its provenance, rejects escapes, and permits an associated return
  only through the owning arena capability. Outside an arena, ordinary text
  remains process-lifetime.
- [x] **3. Growable typed arrays.** Arena-backed `owned[T]` supports checked
  indexing, push, pop and capacity queries without general generics. Slices
  retain their original storage across growth. See [array_push](reference/builtins/array-push.md).
- [x] **4. First-class transferable arena owners.** [Move-only owners](reference/types/arena-owner.md)
  support bindings, assignment, calls, returns, exclusive scoped borrows and
  out-of-order teardown. [Move-only structs](reference/types/structs.md#move-only-owner-structs)
  transfer an owner with its associated arrays, views and buffers. Arrays
  and tagged payloads cannot contain owners or owner structs.
- [ ] **5. General-purpose generics.** Support reusable, type-safe functions
  and value types parameterized by types, building on existing compile-time
  array-length specialization. Define constraints and specialization limits
  while preserving deterministic C99 emission and ownership rules.
- [ ] **6. Extension functions.** Allow functions declared outside a type to
  be called with receiver syntax such as `value.transform()`. Support generic
  receivers and resolve calls at compile time. Define how imports and name
  conflicts interact with module-qualified calls.
- [ ] **7. Maps and sets.** Add practical typed associative and membership
  collections, preferably implemented in Helio using the preceding collection
  and generic facilities. Define key equality, hashing, and memory ownership.
- [ ] **8. Controlled C interoperability.** Design explicit, checked foreign
  declarations and C ABI bindings, including clear boundaries for operations
  whose memory safety cannot be verified. Keep C99 portability and avoid
  introducing external dependencies into the core compiler or runtime.
- [ ] **9. Expanded standard library.** Incrementally supplement existing
  math, text, and file I/O with filesystem operations, time, networking, and
  serialization. Prefer Helio implementations where practical, use thin host
  bridges where needed, and preserve structured recoverable errors.

Keep the language small: classes, inheritance, concurrency, asynchronous
programming, and metaprogramming are not part of this prioritized backlog.

See the canonical [language reference](reference/README.md),
[cookbook](cookbook/README.md), and [example index](examples/README.md)
for current syntax, behavior, and runnable examples.
