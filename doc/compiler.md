# Compiler architecture and bootstrap

This is the short contributor overview. For component boundaries, internal
representations, maintenance rules, and architectural history, see the
[compiler internals guide](internals/README.md) and its
[architecture decision records](internals/decisions/README.md).

Use `make helio_stage0` to build just the C seed. `make test` and the benchmark
runner use Stage 1 by default.

`./helio bootstrap-check` builds a fresh C seed. It concatenates the six
`compiler/*.hlo` modules into one compilation unit, builds Stage 1 with Stage
0, and builds Stage 2 with Stage 1. All stages run the shared tests against fixed
expected stdout, exit statuses, and diagnostics. The script compares emitted C
for the compiler itself byte for byte, and compares the fixture C and
diagnostics after normalizing temporary paths. Bootstrap outputs live in a
temporary directory. The Stage 1 regression suite additionally tests local
source modules, which the C seed does not implement.

| Pass | Helio implementation in Stages 1 and 2 | C code still linked |
| --- | --- | --- |
| Lexer | Tokenization and lexical diagnostics in `compiler/lexer.hlo` | Source file loading and NUL-byte validation |
| Parser | Declarations, local source module and standard math import syntax, types, statements, and precedence-based expressions in `compiler/parser.hlo` | AST storage and construction helpers, module resolution, source loading and span lookup, and floating-point literal validation |
| Diagnostics | Message, caret and source-line rendering | Span tracking and source-line extraction |
| Checker | Expression, statement and block traversal, lexical scoping, bindings and mutability, interpolation, call argument binding, defaults, array-specialization decisions, operator checks, function return paths, arena escapes/relocation, and move flow in `compiler/checker.hlo` | Typed AST, call-slot and symbol storage, concrete array-specialization cloning and interning, move snapshots, entry lookup, type interning, declaration validation, aggregate layout and text lifetime analysis |
| C99 emission | Type spelling, interpolation formatting and assembly, arena, relocation, and slice call spelling, binary expressions, and translation-unit assembly | Ordered AST lowering, including control flow, arena teardown, temporaries, and aggregate layout |
| Driver | Command parsing and dispatch | Source and file I/O, native compiler and process invocation, and temporary-file management |

The seed's C lexer and parser live in `stage0/seed_parser.c`. Stages 1 and 2
use the Helio frontend and link the C AST bridge in `stage0/parser.c`. The
bootstrap frontend uses byte-length inspection and borrowed slices from
`runtime/helio_rt.h`. The parser and checker use typed handles to access C
records. These are compiler internals. Generated C uses the C99 runtime
header and includes the math bridge when the source imports math.

Interpolated results copy bytes into [explicit, iteration, function, caller or process storage](reference/concepts/string-interpolation.md).
Numeric formatting uses local C storage that stays within the generated
expression's scope. Lexical arenas own buffers created with `alloc`.

GitHub Actions runs the test suite, bootstrap parity check, and benchmarks on
Ubuntu with GCC. It also compiles and runs the emitted C
for the math demo with `-lm`.

