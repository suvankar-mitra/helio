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

Find a lesson by [keyword](#keyword-index) or [builtin](#builtin-index), including [parse_int](04-io-and-errors.md#parse-whole-numbers) and [parse_float](04-io-and-errors.md#parse-measurements).

| Part | Chapter | What you will learn |
| --- | --- | --- |
| Start here | [00 · Getting started](00-getting-started.md) | Build, run, build executables, and understand `main`. |
| Core language | [01 · Types, variables, and expressions](01-basics-and-ergonomics.md) | `int`, `float`, `bool`, `string`, `void`, bindings, scopes, operators, and comments. |
| Core language | [02 · Control flow](02-control-flow.md) | Statements, expression-oriented conditionals, conditional and range loops, `break`, and `continue`. |
| Core language | [03 · Functions and value data](03-functions-and-data.md) | Calls, recursion, named/default arguments, bounds-checked arrays, length specialization, value copies, and structs. |
| Programs | [04 · I/O and recoverable errors](04-io-and-errors.md) | Standard streams, arguments, files, exit status, text parsing, tagged outcomes, exhaustive matching, and `?` propagation. |
| Memory | [05A · Collections and automatic storage](05-arenas-and-ownership.md) | Choose storage, grow arrays and manage temporary text. |
| Memory | [05B · Ownership and views](05-b-ownership.md) | Read slices, move handles and return collections safely. |
| Memory | [05C · Byte buffers and text](05-c-buffers.md) | Assemble text and reuse storage. |
| Memory | [05D · Advanced arenas](05-d-advanced-arenas.md) | Relocate allocations and transfer arena owners with their data. |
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
| `arena`, `owned[T]`, `view[T]` | [Choose between an array, an owned handle, and a view](05-arenas-and-ownership.md#choose-between-an-array-an-owned-handle-and-a-view) | [Scoped handles](../reference/types/scoped-handles.md) |
| `owned[buffer]` | [Build text incrementally](05-c-buffers.md#build-text-incrementally) | [Scoped handles](../reference/types/scoped-handles.md) |
| `arena_owner`, `arena_new`, `arena_destroy` | [Transfer an arena between functions](05-d-advanced-arenas.md#transfer-an-arena-between-functions) | [Arena owners](../reference/types/arena-owner.md) |

## Where to learn each capability

Use this guide alongside the [capability matrix](../language-capability-comparison.md).
Every currently implemented capability (including restricted forms of larger
features) is taught in the linked lessons, with runnable examples or a
complete multi-file or interactive program. The reference defines the exact
contracts; the book shows how to use them.

| Capability | Lesson |
| --- | --- |
| Native compilation and CLI | [Native compilation](00-getting-started.md#what-does-native-compilation-mean), [look behind an executable](07-c99-and-debugging.md#look-behind-a-native-executable) |
| Static typing and local type inference | [Primitive types](01-basics-and-ergonomics.md#meet-the-primitive-types), [static types and inference](01-basics-and-ergonomics.md#static-types-and-inference-are-not-opposites) |
| Primitive tuple assignment and multiple returns | [Update several variables at once](01-basics-and-ergonomics.md#update-several-variables-at-once), [return several values](03-functions-and-data.md#return-several-values) |
| Explicit numeric conversions | [Convert numbers](01-basics-and-ergonomics.md#convert-between-integers-and-floats) |
| Integer bitwise operations and checked shifts | [Combine flags](01-basics-and-ergonomics.md#combine-flags-with-bitwise-operators) |
| Named arguments and defaults | [Self-explanatory calls](03-functions-and-data.md#make-calls-self-explanatory) |
| Expression-oriented conditionals | [Conditionals as expressions](02-control-flow.md#conditionals-as-expressions) |
| Value structs and fixed arrays | [Pass and return arrays](03-functions-and-data.md#pass-and-return-arrays-in-functions), [independent struct copies](03-functions-and-data.md#copies-are-independent-values) |
| Bounds-checked indexing | [Bounds checking](03-functions-and-data.md#bounds-checking-protects-memory) |
| Length-independent fixed-array parameters | [Accept several fixed lengths](03-functions-and-data.md#accept-several-fixed-lengths) |
| Generic functions, explicit arguments and defaults | [Reuse one function for several types](03-functions-and-data.md#reuse-one-function-for-several-types) |
| Generic value structs and type defaults | [Make a reusable value struct](03-functions-and-data.md#make-a-reusable-value-struct) |
| Generic owner transfer and associated scoped handles | [Move an arena with its data](05-d-advanced-arenas.md#move-an-arena-with-its-data) |
| String interpolation and formatting | [Format different kinds of values](01-basics-and-ergonomics.md#format-different-kinds-of-values) |
| Tagged optional and result types | [Choose option or result](04-io-and-errors.md#choose-option-or-result) |
| Exhaustive tagged-value matching | [Choose option or result](04-io-and-errors.md#choose-option-or-result) |
| Structured failure propagation | [Return failures early](04-io-and-errors.md#return-failures-early-with-) and [propagate a result](04-io-and-errors.md#propagate-a-result-from-one-function-to-another) |
| Garbage collector-free memory management and lexical arenas | [Understand an arena](05-arenas-and-ownership.md#understand-an-arena-before-using-it) |
| Scoped ownership and move checking | [Moving a handle](05-b-ownership.md#moving-a-handle-does-not-move-the-storage), [lifetime mistakes](05-b-ownership.md#lifetime-mistakes-and-scope-exits) |
| Zero-copy nested arena relocation | [Promote a nested arena](05-d-advanced-arenas.md#promote-a-nested-arena-without-copying) |
| Move-only structs carrying arena-backed data | [Move an arena with its data](05-d-advanced-arenas.md#move-an-arena-with-its-data), [keep the totals and free the readings](05-d-advanced-arenas.md#keep-the-totals-and-free-the-readings) |
| First-class transferable arena owners | [Transfer an arena](05-d-advanced-arenas.md#transfer-an-arena-between-functions) and [move its data](05-d-advanced-arenas.md#move-an-arena-with-its-data) |
| Scoped temporary strings | [Local messages, concatenation and borrowed slices](05-arenas-and-ownership.md#print-a-temporary-message), [caller storage](05-arenas-and-ownership.md#return-a-message-to-the-caller), [iteration storage](05-arenas-and-ownership.md#keep-a-label-after-a-loop), [build short-lived messages in an arena](05-c-buffers.md#build-short-lived-messages-in-an-arena) |
| Automatic local arrays and buffers | [Grow a local collection](05-arenas-and-ownership.md#grow-a-local-collection), [saving text](05-arenas-and-ownership.md#keep-text-from-an-array), [loop storage](05-arenas-and-ownership.md#reclaim-temporary-collections-in-a-loop) |
| Fresh owned results | [Return a fresh array or buffer](05-b-ownership.md#return-a-fresh-array-or-buffer) |
| Runtime-sized typed storage | [Allocate using a runtime size](05-arenas-and-ownership.md#allocate-using-a-size-decided-at-runtime) |
| Source modules and public exports | [Local modules](08-local-modules.md), [export a generic value type](08-local-modules.md#export-a-generic-value-type) |
| Text parsing and validation | [Whole numbers](04-io-and-errors.md#parse-whole-numbers), [measurements](04-io-and-errors.md#parse-measurements), [terminal input](04-io-and-errors.md#read-a-count-from-the-terminal) |
| Byte inspection | [Read and slice bytes](04-io-and-errors.md#inspect-bytes-and-slice-text) |
| Math | [Packing and schedules](06-math-and-algorithms.md#pack-a-shipment-and-schedule-deliveries), [materials](06-math-and-algorithms.md#estimate-materials-for-a-floor), [coordinates](06-math-and-algorithms.md#locate-a-point-on-a-circle) |
| Standard streams and file I/O | [I/O and recoverable errors](04-io-and-errors.md) |
| Growable typed arrays (`array_push`, `array_pop`, `array_capacity`) | [Grow a typed array](05-arenas-and-ownership.md#grow-a-typed-array) |
| Growable byte buffers | [Reuse a growable buffer](05-c-buffers.md#reuse-a-growable-buffer) |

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
| Generic scoped returns, maps and sets | [Owner transfer](05-d-advanced-arenas.md#move-an-arena-with-its-data) and [generic value structs](03-functions-and-data.md#make-a-reusable-value-struct); implement small lookup algorithms yourself |
| Expanded filesystem, time, networking and serialization APIs | [Existing file and stream operations](04-io-and-errors.md#read-and-write-an-entire-file) |
| Public foreign C calls | [Generated C99](07-c99-and-debugging.md#look-behind-a-native-executable) for inspection only |
| Built-in concurrency or thread APIs | Sequential code and loops |
| Official package manager | [Relative source imports](08-local-modules.md) |

## Keyword index

Use Find in your browser or editor to look up a name. Each row links to the lesson and the exact language rules.

| Name | Cookbook lesson | Reference |
| --- | --- | --- |
| `arena` | [Scope allocations](05-arenas-and-ownership.md#understand-an-arena-before-using-it) | [`arena`](../reference/keywords/arena.md) |
| `break` | [Control a loop](02-control-flow.md#skip-or-stop-an-iteration) | [`break`](../reference/keywords/break.md) |
| `continue` | [Control a loop](02-control-flow.md#skip-or-stop-an-iteration) | [`continue`](../reference/keywords/continue.md) |
| `else` | [Choose a branch](02-control-flow.md#choose-with-if) | [`else`](../reference/keywords/else.md) |
| `false` | [Use boolean values](01-basics-and-ergonomics.md#meet-the-primitive-types) | [`false`](../reference/keywords/false.md) |
| `for` | [Repeat a block](02-control-flow.md#repeat-while-a-condition-holds) | [`for`](../reference/keywords/for.md) |
| `func` | [Define functions](03-functions-and-data.md#define-and-return-from-functions) | [`func`](../reference/keywords/func.md) |
| `if` | [Choose a branch](02-control-flow.md#choose-with-if) | [`if`](../reference/keywords/if.md) |
| `import` | [Share functions between files](08-local-modules.md#a-small-module) | [`import`](../reference/keywords/import.md) |
| `in` | [Count through a range](02-control-flow.md#count-through-a-range) | [`in`](../reference/keywords/in.md) |
| `match` | [Handle missing values](04-io-and-errors.md#represent-an-expected-absence-or-failure) | [`match`](../reference/keywords/match.md) |
| `option` | [Handle missing values](04-io-and-errors.md#represent-an-expected-absence-or-failure) | [`option`](../reference/keywords/option.md) |
| `owned` | [Move a handle](05-b-ownership.md#moving-a-handle-does-not-move-the-storage) | [`owned`](../reference/keywords/owned.md) |
| `?` | [Return failures early](04-io-and-errors.md#return-failures-early-with-) | [`?`](../reference/keywords/propagation.md) |
| `pub` | [Share functions between files](08-local-modules.md#a-small-module) | [`pub`](../reference/keywords/pub.md) |
| `result` | [Explain failures](04-io-and-errors.md#choose-option-or-result) | [`result`](../reference/keywords/result.md) |
| `return` | [Define functions](03-functions-and-data.md#define-and-return-from-functions) | [`return`](../reference/keywords/return.md) |
| `struct` | [Group fields](03-functions-and-data.md#model-a-value-with-a-struct) | [`struct`](../reference/keywords/struct.md) |
| `tag` | [Handle missing values](04-io-and-errors.md#represent-an-expected-absence-or-failure) | [`tag`](../reference/keywords/tag.md) |
| `true` | [Use boolean values](01-basics-and-ergonomics.md#meet-the-primitive-types) | [`true`](../reference/keywords/true.md) |
| `val` | [Declare bindings](01-basics-and-ergonomics.md#declare-variables-using-val-and-var) | [`val`](../reference/keywords/val.md) |
| `var` | [Declare bindings](01-basics-and-ergonomics.md#declare-variables-using-val-and-var) | [`var`](../reference/keywords/var.md) |
| `view` | [Read through a view](05-b-ownership.md#read-dynamic-storage-through-a-function) | [`view`](../reference/keywords/view.md) |

## Builtin index

| Name | Cookbook lesson | Reference |
| --- | --- | --- |
| `abs_int` | [Pack and schedule deliveries](06-math-and-algorithms.md#pack-a-shipment-and-schedule-deliveries) | [`abs_int`](../reference/builtins/abs-int.md) |
| `alloc` | [Allocate an array](05-arenas-and-ownership.md#allocate-using-a-size-decided-at-runtime) | [`alloc`](../reference/builtins/alloc.md) |
| `arena_destroy` | [Transfer and release arenas](05-d-advanced-arenas.md#transfer-an-arena-between-functions) | [`arena_destroy`](../reference/builtins/arena-destroy.md) |
| `arena_new` | [Transfer and release arenas](05-d-advanced-arenas.md#transfer-an-arena-between-functions) | [`arena_new`](../reference/builtins/arena-new.md) |
| `arg_at` | [Use arguments and status](04-io-and-errors.md#pass-arguments-and-return-process-status) | [`arg_at`](../reference/builtins/arg-at.md) |
| `arg_count` | [Use arguments and status](04-io-and-errors.md#pass-arguments-and-return-process-status) | [`arg_count`](../reference/builtins/arg-count.md) |
| `array_capacity` | [Grow a typed array](05-arenas-and-ownership.md#grow-a-typed-array) | [`array_capacity`](../reference/builtins/array-capacity.md) |
| `array_pop` | [Grow a typed array](05-arenas-and-ownership.md#grow-a-typed-array) | [`array_pop`](../reference/builtins/array-pop.md) |
| `array_push` | [Grow a typed array](05-arenas-and-ownership.md#grow-a-typed-array) | [`array_push`](../reference/builtins/array-push.md) |
| `buffer_append` | [Build and save text](05-c-buffers.md#reuse-a-growable-buffer) | [`buffer_append`](../reference/builtins/buffer-append.md) |
| `buffer_capacity` | [Build and save text](05-c-buffers.md#reuse-a-growable-buffer) | [`buffer_capacity`](../reference/builtins/buffer-capacity.md) |
| `buffer_clear` | [Build and save text](05-c-buffers.md#reuse-a-growable-buffer) | [`buffer_clear`](../reference/builtins/buffer-clear.md) |
| `buffer_len` | [Build and save text](05-c-buffers.md#reuse-a-growable-buffer) | [`buffer_len`](../reference/builtins/buffer-len.md) |
| `buffer_new` | [Create a byte buffer](05-c-buffers.md#build-text-incrementally) | [`buffer_new`](../reference/builtins/buffer-new.md) |
| `buffer_pop` | [Build and save text](05-c-buffers.md#reuse-a-growable-buffer) | [`buffer_pop`](../reference/builtins/buffer-pop.md) |
| `buffer_push` | [Build and save text](05-c-buffers.md#reuse-a-growable-buffer) | [`buffer_push`](../reference/builtins/buffer-push.md) |
| `buffer_string` | [Build and save text](05-c-buffers.md#reuse-a-growable-buffer) | [`buffer_string`](../reference/builtins/buffer-string.md) |
| `buffer_with_capacity` | [Create a byte buffer](05-c-buffers.md#build-text-incrementally) | [`buffer_with_capacity`](../reference/builtins/buffer-with-capacity.md) |
| `ceil` | [Estimate materials](06-math-and-algorithms.md#estimate-materials-for-a-floor) | [`ceil`](../reference/builtins/ceil.md) |
| `clamp_float` | [Estimate materials](06-math-and-algorithms.md#estimate-materials-for-a-floor) | [`clamp_float`](../reference/builtins/clamp-float.md) |
| `clamp_int` | [Pack and schedule deliveries](06-math-and-algorithms.md#pack-a-shipment-and-schedule-deliveries) | [`clamp_int`](../reference/builtins/clamp-int.md) |
| `cos` | [Calculate coordinates](06-math-and-algorithms.md#locate-a-point-on-a-circle) | [`cos`](../reference/builtins/cos.md) |
| `eprint` | [Write diagnostics](04-io-and-errors.md#read-input-one-line-at-a-time) | [`eprint`](../reference/builtins/eprint.md) |
| `eprintln` | [Write diagnostics](04-io-and-errors.md#read-input-one-line-at-a-time) | [`eprintln`](../reference/builtins/eprintln.md) |
| `exit_code` | [Use arguments and status](04-io-and-errors.md#pass-arguments-and-return-process-status) | [`exit_code`](../reference/builtins/exit-code.md) |
| `fabs` | [Estimate materials](06-math-and-algorithms.md#estimate-materials-for-a-floor) | [`fabs`](../reference/builtins/fabs.md) |
| `file_close` | [Stream files](04-io-and-errors.md#process-lines-and-append-output) | [`file_close`](../reference/builtins/file-close.md) |
| `file_open_append` | [Stream files](04-io-and-errors.md#process-lines-and-append-output) | [`file_open_append`](../reference/builtins/file-open-append.md) |
| `file_open_read` | [Stream files](04-io-and-errors.md#process-lines-and-append-output) | [`file_open_read`](../reference/builtins/file-open-read.md) |
| `file_open_write` | [Stream files](04-io-and-errors.md#process-lines-and-append-output) | [`file_open_write`](../reference/builtins/file-open-write.md) |
| `file_read_line` | [Stream files](04-io-and-errors.md#process-lines-and-append-output) | [`file_read_line`](../reference/builtins/file-read-line.md) |
| `file_write` | [Stream files](04-io-and-errors.md#process-lines-and-append-output) | [`file_write`](../reference/builtins/file-write.md) |
| `float` | [Convert numbers](01-basics-and-ergonomics.md#convert-between-integers-and-floats) | [`float`](../reference/builtins/float.md) |
| `floor` | [Estimate materials](06-math-and-algorithms.md#estimate-materials-for-a-floor) | [`floor`](../reference/builtins/floor.md) |
| `gcd` | [Pack and schedule deliveries](06-math-and-algorithms.md#pack-a-shipment-and-schedule-deliveries) | [`gcd`](../reference/builtins/gcd.md) |
| `int` | [Convert numbers](01-basics-and-ergonomics.md#convert-between-integers-and-floats) | [`int`](../reference/builtins/int.md) |
| `isqrt` | [Pack and schedule deliveries](06-math-and-algorithms.md#pack-a-shipment-and-schedule-deliveries) | [`isqrt`](../reference/builtins/isqrt.md) |
| `lcm` | [Pack and schedule deliveries](06-math-and-algorithms.md#pack-a-shipment-and-schedule-deliveries) | [`lcm`](../reference/builtins/lcm.md) |
| `max_int` | [Pack and schedule deliveries](06-math-and-algorithms.md#pack-a-shipment-and-schedule-deliveries) | [`max_int`](../reference/builtins/max-int.md) |
| `min_int` | [Pack and schedule deliveries](06-math-and-algorithms.md#pack-a-shipment-and-schedule-deliveries) | [`min_int`](../reference/builtins/min-int.md) |
| `parse_float` | [Parse measurements](04-io-and-errors.md#parse-measurements) | [`parse_float`](../reference/builtins/parse-float.md) |
| `parse_int` | [Parse whole numbers](04-io-and-errors.md#parse-whole-numbers) | [`parse_int`](../reference/builtins/parse-int.md) |
| `pow` | [Estimate materials](06-math-and-algorithms.md#estimate-materials-for-a-floor) | [`pow`](../reference/builtins/pow.md) |
| `print` | [Choose an output stream](04-io-and-errors.md#standard-output-and-standard-error) | [`print`](../reference/builtins/print.md) |
| `println` | [Choose an output stream](04-io-and-errors.md#standard-output-and-standard-error) | [`println`](../reference/builtins/println.md) |
| `read_file` | [Work with whole files](04-io-and-errors.md#read-and-write-an-entire-file) | [`read_file`](../reference/builtins/read-file.md) |
| `read_line` | [Read standard input](04-io-and-errors.md#read-input-one-line-at-a-time) | [`read_line`](../reference/builtins/read-line.md) |
| `relocate` | [Promote allocations](05-d-advanced-arenas.md#promote-a-nested-arena-without-copying) | [`relocate`](../reference/builtins/relocate.md) |
| `round` | [Estimate materials](06-math-and-algorithms.md#estimate-materials-for-a-floor) | [`round`](../reference/builtins/round.md) |
| `sin` | [Calculate coordinates](06-math-and-algorithms.md#locate-a-point-on-a-circle) | [`sin`](../reference/builtins/sin.md) |
| `slice` | [Read through a view](05-b-ownership.md#read-dynamic-storage-through-a-function) | [`slice`](../reference/builtins/slice.md) |
| `sqrt` | [Estimate materials](06-math-and-algorithms.md#estimate-materials-for-a-floor) | [`sqrt`](../reference/builtins/sqrt.md) |
| `text_byte` | [Read and slice bytes](04-io-and-errors.md#inspect-bytes-and-slice-text) | [`text_byte`](../reference/builtins/text-byte.md) |
| `text_slice` | [Read and slice bytes](04-io-and-errors.md#inspect-bytes-and-slice-text) | [`text_slice`](../reference/builtins/text-slice.md) |
| `write_file` | [Work with whole files](04-io-and-errors.md#read-and-write-an-entire-file) | [`write_file`](../reference/builtins/write-file.md) |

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
