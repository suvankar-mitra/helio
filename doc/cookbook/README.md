# The Helio Book

This is the reading path for Helio: begin with a runnable program, learn the
ordinary value language, then add control flow, functions, data, I/O, and
explicitly scoped memory. Each chapter explains the everyday rule first and
links to the reference when you need the complete contract. The
[language reference](../reference/README.md) is authoritative for syntax,
evaluation order, diagnostics, edge cases, and limits; this book deliberately
teaches rather than restating that specification.

Run all commands from the repository root. Each standalone `helio` recipe is
followed by its exact output; `make test` verifies those pairs. Multi-file and
interactive examples link to complete runnable programs.

| Part | Chapter | What you will learn |
| --- | --- | --- |
| Start here | [00 · Getting started](00-getting-started.md) | Build, run, build executables, and understand `main`. |
| Core language | [01 · Types, variables, and expressions](01-basics-and-ergonomics.md) | `int`, `float`, `bool`, `string`, `void`, bindings, scopes, operators, and comments. |
| Core language | [02 · Control flow](02-control-flow.md) | Statements, expression-oriented conditionals, conditional and range loops, `break`, and `continue`. |
| Core language | [03 · Functions and value data](03-functions-and-data.md) | Calls, recursion, named/default arguments, bounds-checked arrays, length specialization, value copies, and structs. |
| Programs | [04 · I/O and recoverable errors](04-io-and-errors.md) | Standard streams, arguments, files, exit status, text parsing, tagged outcomes, exhaustive matching, and `?` propagation. |
| Memory | [05 · Arenas, ownership, and views](05-arenas-and-ownership.md) | Growable typed arrays, moves, slices, caller arenas, lifetime checks, reusable text buffers, and zero-copy relocation. |
| Library | [06 · Math and algorithms](06-math-and-algorithms.md) | The math import, numeric rules, and worked algorithms. |
| Tooling | [07 · C99, diagnostics, and bootstrap](07-c99-and-debugging.md) | Generated C, errors, sanitizers, and self-hosting verification. |
| Organization | [08 · Local modules](08-local-modules.md) | Relative imports, public APIs, namespaces, and diagnostics. |

## Where to learn each type

| Type | Lesson | Reference |
| --- | --- | --- |
| `int`, `float`, `bool`, `string`, `void` | [Primitive types](01-basics-and-ergonomics.md#meet-the-primitive-types) | [Primitive values](../reference/types/primitive-values.md) |
| `[T; N]` | [Fixed-size arrays](03-functions-and-data.md#understand-fixed-size-arrays) | [Arrays](../reference/types/arrays.md) |
| `[T]` parameter | [Accept several fixed lengths](03-functions-and-data.md#accept-several-fixed-lengths) | [Arrays](../reference/types/arrays.md) |
| User-defined structs | [Model a value with a struct](03-functions-and-data.md#model-a-value-with-a-struct) | [Structs](../reference/types/structs.md) |
| `option[T]`, `result[T, E]` | [Expected absence or failure](04-io-and-errors.md#represent-an-expected-absence-or-failure) | [Options and results](../reference/types/tagged-types.md) |
| `arena`, `owned[T]`, `view[T]`, `owned[buffer]` | [Choose between an array, an owned handle, and a view](05-arenas-and-ownership.md#choose-between-an-array-an-owned-handle-and-a-view) | [Scoped handles](../reference/types/scoped-handles.md) |
| `arena_owner`, `arena_new`, `arena_destroy` | [Transfer an arena between functions](05-arenas-and-ownership.md#transfer-an-arena-between-functions) | [Arena owners](../reference/types/arena-owner.md) |

## Where to learn each capability

Use this guide alongside the [README capability matrix](../../README.md#language-capability-comparison).
Every currently implemented capability (including restricted forms of larger
features) is taught in the linked lessons, with runnable examples or a
complete multi-file or interactive program. The reference defines the exact
contracts; the book shows how to use them.

| Capability | Lesson |
| --- | --- |
| Native compilation and CLI | [Native compilation](00-getting-started.md#what-does-native-compilation-mean), [look behind an executable](07-c99-and-debugging.md#look-behind-a-native-executable) |
| Static typing and local type inference | [Primitive types](01-basics-and-ergonomics.md#meet-the-primitive-types), [static types and inference](01-basics-and-ergonomics.md#static-types-and-inference-are-not-opposites) |
| Explicit numeric conversions | [Static types and inference](01-basics-and-ergonomics.md#static-types-and-inference-are-not-opposites) |
| Integer bitwise operations and checked shifts | [Static types and inference](01-basics-and-ergonomics.md#static-types-and-inference-are-not-opposites) |
| Named arguments and defaults | [Self-explanatory calls](03-functions-and-data.md#make-calls-self-explanatory) |
| Expression-oriented conditionals | [Conditionals as expressions](02-control-flow.md#conditionals-as-expressions) |
| Value structs and fixed arrays | [Pass and return arrays](03-functions-and-data.md#pass-and-return-arrays-in-functions), [independent struct copies](03-functions-and-data.md#copies-are-independent-values) |
| Bounds-checked indexing | [Bounds checking](03-functions-and-data.md#bounds-checking-protects-memory) |
| Length-independent fixed-array parameters | [Accept several fixed lengths](03-functions-and-data.md#accept-several-fixed-lengths) |
| String interpolation and formatting | [Format different kinds of values](01-basics-and-ergonomics.md#format-different-kinds-of-values) |
| Tagged optional and result types | [Choose option or result](04-io-and-errors.md#choose-option-or-result) |
| Exhaustive tagged-value matching | [Choose option or result](04-io-and-errors.md#choose-option-or-result) |
| Structured failure propagation | [Return failures early](04-io-and-errors.md#return-failures-early-with-) and [propagate a result](04-io-and-errors.md#propagate-a-result-from-one-function-to-another) |
| Garbage collector-free memory management and lexical arenas | [Understand an arena](05-arenas-and-ownership.md#understand-an-arena-before-using-it) |
| Scoped ownership and move checking | [Moving a handle](05-arenas-and-ownership.md#moving-a-handle-does-not-move-the-storage), [lifetime mistakes](05-arenas-and-ownership.md#lifetime-mistakes-and-scope-exits) |
| Zero-copy nested arena relocation | [Promote a nested arena](05-arenas-and-ownership.md#promote-a-nested-arena-without-copying) |
| Move-only structs carrying arena-backed data | [Move an arena with its data](05-arenas-and-ownership.md#move-an-arena-with-its-data), [keep the totals and free the readings](05-arenas-and-ownership.md#keep-the-totals-and-free-the-readings) |
| First-class transferable arena owners | [Transfer an arena](05-arenas-and-ownership.md#transfer-an-arena-between-functions) and [move its data](05-arenas-and-ownership.md#move-an-arena-with-its-data) |
| Scoped temporary strings | [Local messages, concatenation and borrowed slices](05-arenas-and-ownership.md#print-a-temporary-message), [caller storage](05-arenas-and-ownership.md#return-a-message-to-the-caller), [iteration storage](05-arenas-and-ownership.md#keep-a-label-after-a-loop), [build short-lived messages in an arena](05-arenas-and-ownership.md#build-short-lived-messages-in-an-arena) |
| Automatic local arrays and buffers | [Grow a local collection](05-arenas-and-ownership.md#grow-a-local-collection), [saving text](05-arenas-and-ownership.md#keep-text-from-an-array), [loop storage](05-arenas-and-ownership.md#reclaim-temporary-collections-in-a-loop) |
| Fresh owned results | [Return a fresh array or buffer](05-arenas-and-ownership.md#return-a-fresh-array-or-buffer) |
| Runtime-sized typed storage | [Allocate using a runtime size](05-arenas-and-ownership.md#allocate-using-a-size-decided-at-runtime) |
| Source modules and public exports | [Local modules](08-local-modules.md) |
| Standard streams and file I/O | [I/O and recoverable errors](04-io-and-errors.md) |
| Growable typed arrays (`array_push`, `array_pop`, `array_capacity`) | [Grow a typed array](05-arenas-and-ownership.md#grow-a-typed-array) |
| Growable byte buffers | [Reuse a growable buffer](05-arenas-and-ownership.md#reuse-a-growable-buffer) |

The checklist also covers capabilities beyond the comparison matrix:
ordinary and recursive calls, comments, scoping, short-circuit logic, byte
inspection, integer and float text parsing, arena-associated function returns,
math, and compiler diagnostics. Those are taught in the chapter sequence above.

### What is not available yet?

Do not look for syntax for the following pending or unsupported capabilities.
The [feature checklist](../features.md#remaining-work-in-priority-order) records
their priorities; this book will teach them when implemented.

| Missing capability | What you can use today |
| --- | --- |
| General type generics, maps and sets | [Fixed arrays](03-functions-and-data.md#understand-fixed-size-arrays) and runtime-sized arena allocations; implement small lookup algorithms yourself |
| Expanded filesystem, time, networking and serialization APIs | [Existing file and stream operations](04-io-and-errors.md#read-and-write-an-entire-file) |
| Public foreign C calls | [Generated C99](07-c99-and-debugging.md#look-behind-a-native-executable) for inspection only |
| Built-in concurrency or thread APIs | Sequential code and loops |
| Official package manager | [Relative source imports](08-local-modules.md) |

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
