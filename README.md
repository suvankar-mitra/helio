<h1><img src="assets/helio-icon.svg" width="32" align="absmiddle" alt="" /> Helio</h1>

Helio is a statically typed toy language that compiles through C99 to a native
executable. The checkout needs a POSIX system, Make, and a C compiler such as
Clang or GCC. `make` builds the C seed as `./helio_stage0`, then uses it to
build the Stage 1 compiler as `./helio`. The seed uses C99 and POSIX process
and temporary-file APIs.

> [!WARNING]
> **Experimental / Hobby Project:** Helio is a new hobby programming language in active development. **Do not use it in production.** It has not been security audited, and breaking changes, compiler bugs, and unpatched vulnerabilities should be expected.

## Project status and support

Helio `0.2.0` is published as an experimental learning compiler, not a stable
application platform. The continuous-integration matrix verifies macOS with
Clang and Ubuntu with GCC; other POSIX/C99 environments may work but are not
currently part of the compatibility commitment. Windows is not supported.

Before using or contributing, read the [roadmap](ROADMAP.md),
[contribution guide](CONTRIBUTING.md), and [feature checklist](doc/features.md).
Current intentional limits include file-relative source modules only (no package
manager or dynamic loading), line-oriented streaming file reads, no garbage
collector or exceptions, and
remaining C-hosted compiler storage and OS services.

Read [The Helio Book](doc/cookbook/README.md) for a guided path from a first
program through control flow, data, I/O, memory, libraries, and compiler
tooling. Use the [language reference](doc/reference/README.md) for the
canonical syntax and behaviour of every feature. Browse the [runnable
examples](doc/examples/README.md) when you want a complete program by
language concept.
The [feature checklist](doc/features.md) tracks what Helio supports and what
remains for a small, general-purpose language.

```sh
make
./helio --version
./helio run doc/examples/basics/hello_world.hlo
./helio build doc/examples/functions/recursive_fibonacci.hlo -o /tmp/helio-fib
./helio emit-c doc/examples/aggregates/array_of_structs.hlo
make test
./helio bootstrap-check
make clean
```

Set `CC` to a single compiler executable to override `cc`. The Helio compiler
locates its runtime, standard library, and bootstrap sources using the absolute
checkout path captured at build time. To compile emitted C independently, put
`-lm` after the source or object files when the program calls C math functions.

```sh
./helio emit-c doc/examples/math/named_arguments_in_math.hlo > /tmp/helio-math.c
cc -std=c99 -I runtime /tmp/helio-math.c -o /tmp/helio-math -lm
```

## Versioning

`stage0/version.h` is the source of truth for the language and compiler release
version. All compiler stages currently report `helio 0.2.0`.
Development builds use the `-dev` suffix and releases use `MAJOR.MINOR.PATCH`.
The `0.x` series is pre-1.0. Bump the minor version for language or CLI changes
and the patch version for compatible fixes. The VS Code extension has its own
version in `editors/vscode-helio/package.json`.

## Language

Every Helio program starts in its required `main` function. Declare it with
no parameters as `func main()`, `func main() -> void`, or
`func main() -> int`. When `main` finishes normally, a void result gives
exit status 0 and an integer result gives its value modulo 256. Use
`arg_count()` and `arg_at(i)` to read command-line arguments.

```kotlin
struct Point { x: int, y: int }

func sum(points: [Point; 2]) -> int {
    var total = 0;
    for i in 0..points.len {
        total += points[i].x + points[i].y;
    }
    total;
}

func main() {
    val points = [Point { x: 1, y: 2 }, Point { x: 3, y: 4 }];
    println(sum(points));
}
```

- `//` starts a line comment. `/* ... */` starts a block comment that can
  span lines. The first `*/` ends the block comment.
- `val` and parameters are immutable. `var` permits assignment and updates to
  its fields and elements. Blocks provide lexical scopes and allow shadowing.
- Types are `int` (signed 64-bit), `float` (double), `bool`, `string` (byte
  string), `void`, fixed-size arrays, and value structs. Operators require
  matching types. Integers trap on overflow and division by zero. String
  concatenation uses `+` and comparisons use byte order. Primitive equality
  includes strings. Arrays and structs do not have equality operators.
- Terminate bindings, expression statements, and `return`, `break`, and
  `continue` with `;`. The final expression of a value-producing block also
  ends with `;` and supplies the block's value. A non-void function can return
  that value implicitly. Standalone control-flow blocks end at their closing
  brace. An `if` used as a value requires an `else` and matching results on
  the branches that reach the join.
  Range loops use an exclusive end and evaluate both endpoints once. Operands
  and arguments evaluate left to right, and `&&` and `||` short-circuit.
- In a string literal, `$name` inserts a binding and `${expression}` inserts
  an expression. Interpolation accepts `int`, `float`, `bool`, and `string`.
  Format aggregates by projecting fields or by calling a function that returns
  a string. Use `\$` for a literal dollar and `\\` for a literal backslash.
- Function calls take positional arguments followed by optional named arguments.
  Explicit expressions evaluate once in source order. Omitted parameters use
  their defaults in declaration order after the explicit arguments. Builtins
  take positional arguments.
- Defaults are checked at declaration time. They can use primitive and aggregate
  literals, operators, indexing, field access, interpolation, and conditionals
  with expression-only branches. Omitted defaults evaluate at the call site,
  where the usual overflow and bounds checks apply.
- Arrays are statically sized and bounds-checked. Struct literals use named
  fields and supply each field once. Assignment, arguments, and return values
  copy aggregates. Recursive value types and empty aggregates are unsupported.
- `print` and `println` take one primitive value and write stdout; `eprint` and
  `eprintln` do the same for stderr. `read_line()` returns `some(line)` for
  each stdin line and `none` at EOF. `read_file(path)` returns a string and
  `write_file(path, text)` writes its bytes. `file_open_read`,
  `file_open_write`, and `file_open_append` create explicit file streams;
  `file_read_line`, `file_write`, and `file_close` process them incrementally.
  `arg_count()` and `arg_at(i)` expose the built executable's arguments without
  its name. `exit_code(n)` exits immediately with status `n` modulo 256.
- A program starts from one source file and can import `math` plus local,
  file-relative `.hlo` modules. Local module exports are explicit (`pub func`
  and `pub struct`) and are accessed through the imported file basename, such
  as `import "./text_tools.hlo"; text_tools.trim(...)`. Identifiers use ASCII
  letters, digits, and underscores. Source
  diagnostic columns count bytes. Array sizes and native object sizes are
  subject to the C toolchain's limits.

```kotlin
func greet(name: string = "world", count: int = 1) -> string {
    "Hello, $name (visit ${count})";
}

func main() {
    println(greet());
    println(greet(count: 2, name: "Helio"));
}
```

The [basics](doc/examples/README.md#basics),
[control flow](doc/examples/README.md#control-flow),
[functions](doc/examples/README.md#functions), and
[arrays and structs](doc/examples/README.md#arrays-and-structs) examples
cover the syntax above. See the [I/O examples](doc/examples/README.md#input-output-and-process-status)
for printing, command-line arguments, file copying, and exit status.

## Recoverable errors

Use `option[T]` for a value that can be absent and `result[T, E]` for success
or failure with a reason. Construct variants with `tag` and handle both cases
with `match`. A `match` can run statements or produce a value. See the
[optional lookup](doc/examples/recoverable-errors/option_value_or_absence.hlo)
and [success and error](doc/examples/recoverable-errors/result_success_and_error.hlo)
examples.

Inside a function returning a compatible tagged type, postfix `?` unwraps the
success payload and returns the active failure (`none`, or `err` with the same
error type) immediately. Use `? else return value` when a caller chooses an
explicit fallback return instead. See the [fallible early return
example](doc/examples/recoverable-errors/fallible_early_return.hlo).

## Arenas and views

```kotlin
func first(items: view[int]) -> int {
    items[0];
}

func consume(items: owned[int], offset: int = 0) -> int {
    items[0] + offset;
}

func main() {
    arena scratch {
        val buffer = alloc(scratch, 4, 7);
        val middle = slice(buffer, 1, 3);
        println(first(middle));                 // 7
        println(consume(offset: 1, items: buffer)); // 8
        println(middle.len);                    // 2
    }
}
```

- `alloc(arena_name, count, initial)` returns `owned[T]`. It evaluates
  `initial` once and copies the value into each element. `slice(buffer, start,
  end)` returns a copyable `view[T]` over a half-open range of an owned buffer
  or another view. Both support `.len` and bounds-checked read indexing.
  A `var` owned handle also supports bounds-checked writes such as
  `buffer[i] = value`. Views are read-only aliases and see writes to their
  backing storage.
- Binding, assigning, or passing an owned handle transfers it. Reading the
  source afterward is a compile error. Owned assignment is a statement-style
  operation with a `void` result. A moved binding stays moved. When multiple
  branches can reach a read, the handle must be live on every path. A repeating
  loop may move handles declared within the iteration.
- A view can outlive a move of the handle it was sliced from. The lexical arena
  owns the backing memory and frees it on fallthrough, `return`, `break`, or
  `continue` when the transfer leaves the arena. Process exit releases any
  arenas still active.
- Functions can take owned handles and views as parameters. The checker
  rejects scoped return types, scoped elements in arrays and structs, and
  storing an arena-backed value in a binding that could outlive its arena.
  For a mutable owned handle or view binding, lifetime checks use the
  binding's declaration depth.
- `buffer_new(arena)` and `buffer_with_capacity(arena, capacity)` create a
  growable `owned[buffer]` in that arena. Its query and mutation builtins borrow
  the handle; `buffer_pop` removes and returns the last byte, while
  `buffer_string` produces an immutable runtime-owned copy that
  survives later mutations and arena teardown. See the
  [reusable buffer example](doc/examples/memory/reusable_buffers.hlo).

The [arena examples](doc/examples/README.md#arenas-ownership-and-views)
show allocation, handle moves, re-slicing, and scope exits.

## Math

Add `import math;` before the first declaration to bring the math functions
and the float constants `PI` and `E` into the file. The imported functions
share the file's function namespace. Local bindings can shadow the constants.

| Implementation | Functions |
| --- | --- |
| Helio in `stdlib/math.hlo` | `abs_int`, `min_int`, `max_int`, `clamp_int`, `gcd`, `lcm`, `isqrt`, `clamp_float` |
| C99 `math.h` | `fabs`, `sqrt`, `floor`, `ceil`, `round`, `sin`, `cos`, `pow` |

`isqrt` returns the floor of the square root and traps on negative integers.
`gcd` and `lcm` return nonnegative integers, with `gcd(0, 0) == 0` and
`lcm(a, 0) == 0`. Integer results outside the signed 64-bit range trap.
Pass ordered bounds to either clamp. `clamp_float` uses ordinary comparisons
and preserves a NaN or signed zero that passes through unchanged. The C99
functions take floats and preserve the platform's math behavior for NaN,
infinity, and signed zero.

| Run | Example |
| --- | --- |
| `./helio run doc/examples/algorithms/primality_by_trial_division.hlo` | Tests negative numbers, zero, one, primes, and composites using trial division up to `isqrt(n)`. |
| `./helio run doc/examples/algorithms/sieve_of_eratosthenes.hlo` | Lists and counts the ten primes through 30 using an arena-owned buffer and a read-only view. |
| `./helio run doc/examples/math/named_arguments_in_math.hlo` | Combines integer and float math with interpolation, named arguments, and defaults. |

The [integer helpers](doc/examples/math/integer_math_helpers.hlo) and
[floating-point math](doc/examples/math/float_math_and_constants.hlo)
programs exercise the full math API.

## Syntax comparison

Each version sums the integers from 1 up to a limit of 5, excluding the limit,
and prints `10`. The examples show typed parameters, immutable bindings,
mutable accumulators, range loops, and return values.

### C

```c
#include <stdio.h>
int sum(int limit) {
    int total = 0;
    for (int i = 1; i < limit; ++i) {
        total += i;
    }
    return total;
}
int main(void) {
    const int limit = 5;
    printf("%d\n", sum(limit));
    return 0;
}
```

### Rust

```rust
fn sum(limit: i32) -> i32 {
    let mut total = 0;
    for i in 1..limit {
        total += i;
    }
    total
}
fn main() {
    let limit = 5;
    println!("{}", sum(limit));
}
```

### Kotlin

```kotlin
fun sum(limit: Int): Int {
    var total = 0
    for (i in 1 until limit) {
        total += i
    }
    return total
}
fun main() {
    val limit = 5
    println(sum(limit))
}
```

### Java

```java
class Main {
    static int sum(int limit) {
        int total = 0;
        for (int i = 1; i < limit; ++i) {
            total += i;
        }
        return total;
    }
    public static void main(String[] args) {
        final int limit = 5;
        System.out.println(sum(limit));
    }
}
```

### Helio

```helio
func sum(limit: int) -> int {
    var total = 0;
    for i in 1..limit {
        total += i;
    }
    total;
}
func main() {
    val limit = 5;
    println(sum(limit));
}
```

## Bootstrap

Use `make helio_stage0` to build just the C seed. `make test` and the benchmark
runner use Stage 1 by default.

`helio bootstrap-check` builds a fresh C seed. It concatenates the six
`compiler/*.hlo` modules into one compilation unit, builds Stage 1 with Stage
0, and builds Stage 2 with Stage 1. All stages run the same tests against fixed
expected stdout, exit statuses, and diagnostics. The script compares emitted C
for the compiler itself byte for byte, and compares the fixture C and
diagnostics after normalizing temporary paths. Bootstrap outputs live in a
temporary directory.

| Pass | Helio implementation in Stages 1 and 2 | C code still linked |
| --- | --- | --- |
| Lexer | Tokenization and lexical diagnostics in `compiler/lexer.hlo` | Source file loading and NUL-byte validation |
| Parser | Declarations, standard math import syntax, types, statements, and precedence-based expressions in `compiler/parser.hlo` | AST storage and construction helpers, source loading and span lookup, and floating-point literal validation |
| Diagnostics | Message, caret and source-line rendering | Span tracking and source-line extraction |
| Checker | Expression, statement and block traversal, lexical scoping, bindings and mutability, interpolation, call argument binding, defaults, operator checks, function return paths, arena escapes, and move flow in `compiler/checker.hlo` | Typed AST, call-slot and symbol storage, move snapshots, entry lookup, type interning, declaration validation, and aggregate layout |
| C99 emission | Type spelling, interpolation formatting and assembly, arena and slice call spelling, binary expressions, and translation-unit assembly | Ordered AST lowering, including control flow, arena teardown, temporaries, and aggregate layout |
| Driver | Command parsing and dispatch | Source and file I/O, native compiler and process invocation, and temporary-file management |

The seed's C lexer and parser live in `stage0/seed_parser.c`. Stages 1 and 2
use the Helio frontend and link the C AST bridge in `stage0/parser.c`. The
bootstrap frontend uses byte-length inspection and borrowed slices from
`runtime/helio_rt.h`. The parser and checker use typed handles to access C
records. These are compiler internals. Generated C uses the C99 runtime
header and includes the math bridge when the source imports math.

Interpolated results copy bytes into strings owned by the runtime until process
exit. Numeric formatting uses local C storage that stays within the generated
expression's scope. Lexical arenas own buffers created with `alloc`.

GitHub Actions runs the test suite, bootstrap parity check, and benchmarks on
macOS with Clang and Ubuntu with GCC. It also compiles and runs the emitted C
for the math demo with `-lm`.

## Authorship & AI Collaboration

Helio was built primarily by AI coding agents (including Codex for autonomous implementation, test authoring, and bootstrap verification, alongside Gemini for architecture and spec iterations) with a human collaborator steering the direction.

- **Human role:** Defined the language vision, constraints (no GC, C99 transpilation, Kotlin-style `val`/`var` ergonomics, self-hosting goals), acceptance bar, release milestones, and final sign-off.
- **AI role:** Drafted and refactored the Stage 0 seed, self-hosted `.hlo` passes, runtime helpers, test suites, benchmarks, and CI workflows.
