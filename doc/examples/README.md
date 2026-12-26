# Helio examples

Run these programs from the repository root after building Helio. Each source
file starts with a command, a description of the behavior and the expected
output. For a helper module, the command runs its importing program.

```sh
make
./helio run doc/examples/basics/hello_world.hlo
```

`make test` checks each program's output and exit status with `build`, `run`,
and strict standalone C99 compilation of its `emit-c` output. The bootstrap
check runs the shared examples with all three compiler stages (local modules
are tested with Stage 1 only). For canonical
language rules, see the [language reference](../reference/README.md); for a
guided path, see the [cookbook](../cookbook/README.md).

## Basics

| Program | Demonstrates |
| --- | --- |
| [hello_world.hlo](basics/hello_world.hlo) | The parameterless `main` entry point and `println`. |
| [primitive_values_and_scopes.hlo](basics/primitive_values_and_scopes.hlo) | `int`, `float`, `bool`, `string`, and `void`, explicit types and inference, `val`, `var`, assignment, boolean literals, and block shadowing. |
| [tuple_assignment.hlo](basics/tuple_assignment.hlo) | Nested primitive tuple patterns, wildcards, left-to-right evaluation, and parallel swaps. |
| [numeric_conversions_and_bitwise.hlo](basics/numeric_conversions_and_bitwise.hlo) | Explicit `int`/`float` conversions, bitwise operators, and checked shifts. |
| [operators_and_short_circuiting.hlo](basics/operators_and_short_circuiting.hlo) | Arithmetic, precedence, parentheses, unary negation, remainder, comparisons, compound assignment, and short-circuit logic. |
| [line_and_block_comments.hlo](basics/line_and_block_comments.hlo) | Line comments, multi-line block comments, inline block comments, and comment delimiters inside strings. |
| [string_operations_and_interpolation.hlo](basics/string_operations_and_interpolation.hlo) | Concatenation, byte comparison, embedded NUL, escapes, and interpolation of all four primitive value types. |
| [text_inspection_and_parsing.hlo](basics/text_inspection_and_parsing.hlo) | Byte length, checked byte access and slices, and fallible integer and float parsing with `option`. |
| [parsing_extensions.hlo](basics/parsing_extensions.hlo) | Initial string parsing receiver forms with and without parentheses, alongside the original function call. |

## Control flow

| Program | Demonstrates |
| --- | --- |
| [if_statements_and_expressions.hlo](control-flow/if_statements_and_expressions.hlo) | `if`, `else if`, and `else` statements, plus using an `if` result as a value. |
| [conditional_expression_evaluation.hlo](control-flow/conditional_expression_evaluation.hlo) | Value-producing chains, nested expressions, multi-statement branches, evaluation order, skipped branches, and early function returns. |
| [condition_loops_and_loop_control.hlo](control-flow/condition_loops_and_loop_control.hlo) | Condition-based `for`, `break`, and `continue`. |
| [half_open_range_loops.hlo](control-flow/half_open_range_loops.hlo) | `for … in`, exclusive upper bounds, empty ranges, and capturing the bound once. |

## Functions

| Program | Demonstrates |
| --- | --- |
| [explicit_and_final_expression_returns.hlo](functions/explicit_and_final_expression_returns.hlo) | Typed parameters, explicit and final-expression returns, and early void return. |
| [multiple_returns.hlo](functions/multiple_returns.hlo) | Nested primitive return shapes, forwarding, and call-based destructuring. |
| [named_and_default_arguments.hlo](functions/named_and_default_arguments.hlo) | Positional and named calls, constant defaults, and source-order evaluation of named arguments. |
| [recursive_fibonacci.hlo](functions/recursive_fibonacci.hlo) | Recursion and an `if` expression as the return value. |
| [generic_identity.hlo](functions/generic_identity.hlo) | Inferred generic function specializations for primitives and fixed arrays, repeated type checks, and recursion. |
| [generic_nested_types.hlo](functions/generic_nested_types.hlo) | Infer type parameters through arrays, options and results, then return nested generic values. |
| [generic_explicit_defaults.hlo](functions/generic_explicit_defaults.hlo) | Explicit function type arguments, trailing defaults, and return-only parameters. |
| [generic_owner.hlo](functions/generic_owner.hlo) | Transfer a generic owner struct and pass scoped handles to a generic function. |

## Arrays and structs

| Program | Demonstrates |
| --- | --- |
| [fixed_arrays_and_value_copies.hlo](aggregates/fixed_arrays_and_value_copies.hlo) | Fixed and nested arrays, checked indexing, `.len`, element updates, and copying arrays across a call. |
| [length_independent_parameters.hlo](aggregates/length_independent_parameters.hlo) | Compile-time specialization of one array parameter for multiple fixed lengths. |
| [struct_fields_and_value_copies.hlo](aggregates/struct_fields_and_value_copies.hlo) | Struct declarations, named field initialization, projection, mutation, and value copies. |
| [array_of_structs.hlo](aggregates/array_of_structs.hlo) | Combining arrays and structs, updating a nested field, and iterating over the array. |
| [generic_value_structs.hlo](aggregates/generic_value_structs.hlo) | Explicit type arguments for reusable value structs, nested fields, and generic functions over structs. |

## Arenas, ownership, and views

| Program | Demonstrates |
| --- | --- |
| [function-text.hlo](memory/function-text.hlo) | Share temporary storage between two messages in one function. |
| [local-text.hlo](memory/local-text.hlo) | Use a local string across calls, branches and borrowed slices. |
| [iteration-text.hlo](memory/iteration-text.hlo) | Release temporary messages while retaining a label after a loop. |
| [caller-text.hlo](memory/caller-text.hlo) | Return greetings to a caller across explicit blocks and loop iterations. |
| [local-collections.hlo](memory/local-collections.hlo) | Grow an empty array and assemble a label without naming an arena. |
| [iteration-collections.hlo](memory/iteration-collections.hlo) | Keep a slice for one row while releasing temporary buffers after each column. |
| [fresh-collections.hlo](memory/fresh-collections.hlo) | Return a fresh array and read a slice after the helper exits. |
| [collection-text.hlo](memory/collection-text.hlo) | Save text through a view before replacing and popping elements. |
| [arena_allocation_and_owned_moves.hlo](memory/arena_allocation_and_owned_moves.hlo) | Runtime-sized `alloc`, single evaluation of the initializer, checked reads and writes, and moves through bindings, assignment, and calls. |
| [read_only_views_and_subslices.hlo](memory/read_only_views_and_subslices.hlo) | `slice` on buffers and views, empty views, checked indexing, and aliasing across a write or move. |
| [arena_lifetimes_and_scope_exits.hlo](memory/arena_lifetimes_and_scope_exits.hlo) | Arena teardown on fallthrough, `return`, `break`, and `continue`, and returning a copied element. |
| [arena-associated-returns.hlo](memory/arena-associated-returns.hlo) | Allocating into a caller capability and returning an `owned` handle with an explicit arena contract. |
| [lexical-and-owned-arenas.hlo](memory/lexical-and-owned-arenas.hlo) | Free temporary readings each day and transfer the daily totals. [Walkthrough](../cookbook/05-d-advanced-arenas.md#keep-the-totals-and-free-the-readings) |
| [arena-owner-struct.hlo](memory/arena-owner-struct.hlo) | Pass an arena, growable array and slice together and read them after transfer. |
| [arena-owner.hlo](memory/arena-owner.hlo) | Borrow and transfer an arena, then release two arenas out of creation order. |
| [arena-relocation.hlo](memory/arena-relocation.hlo) | Promoting an inner arena's allocations into its enclosing owner without copying. |
| [arena-associated-parameters.hlo](memory/arena-associated-parameters.hlo) | Passing a view as an ordinary, non-owning function parameter. |
| [transitive-arena-allocation.hlo](memory/transitive-arena-allocation.hlo) | Propagating an arena-associated owned result through a helper call. |
| [multiple-arena-capabilities.hlo](memory/multiple-arena-capabilities.hlo) | Allocating through two independent caller arenas while returning storage from the declared one. |
| [multiple-arena-aliases.hlo](memory/multiple-arena-aliases.hlo) | Passing the same arena to multiple capability parameters safely. |
| [growable_arrays.hlo](memory/growable_arrays.hlo) | Collect readings, inspect capacity and pop the last value. |
| [reusable_buffers.hlo](memory/reusable_buffers.hlo) | Growable mutable byte/text buffers, clearing, reuse, and immutable string copies. |

## Recoverable errors

| Program | Demonstrates |
| --- | --- |
| [option_value_or_absence.hlo](recoverable-errors/option_value_or_absence.hlo) | Safe lookup with `option[T]`, `some`, `none`, and a `match` statement. |
| [result_success_and_error.hlo](recoverable-errors/result_success_and_error.hlo) | Returning `result[T, E]`, constructing `ok` and `err` with `tag`, and using `match` as an expression. |
| [nested_tags_and_scoped_payloads.hlo](recoverable-errors/nested_tags_and_scoped_payloads.hlo) | Nested tags and matching an option that owns an arena-backed buffer. |
| [fallible_early_return.hlo](recoverable-errors/fallible_early_return.hlo) | Postfix `?` propagation and `? else return` fallbacks. |

## Input, output, and process status

| Program | Demonstrates |
| --- | --- |
| [printing_to_stdout.hlo](io/printing_to_stdout.hlo) | `print` and `println` for primitive values, including a blank line. |
| [standard_streams.hlo](io/standard_streams.hlo) | `read_line`, stdout, and stderr as separate byte streams. |
| [command_line_arguments.hlo](io/command_line_arguments.hlo) | `arg_count` and `arg_at`, including an explicitly empty argument. |
| [copy_whole_file.hlo](io/copy_whole_file.hlo) | `read_file` and `write_file` with command-line paths and binary data. |
| [streaming_files.hlo](io/streaming_files.hlo) | Explicit file streams for line-by-line copying and incremental writes. |
| [process_exit_status.hlo](io/process_exit_status.hlo) | Integer return from `main`, immediate exit with `exit_code`, and status reduction modulo 256. |

`helio run` invokes the program without arguments. Build an executable to pass
arguments. This session uses a temporary directory because the copy program
creates or truncates the output path. The last two commands print statuses
`3` and `2`.

```sh
(
    set -eu
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT

    ./helio build doc/examples/io/command_line_arguments.hlo -o "$work/arguments"
    "$work/arguments" "Helio world" ""

    ./helio build doc/examples/io/copy_whole_file.hlo -o "$work/copy-whole-file"
    printf 'hello\000Helio\n' > "$work/input"
    "$work/copy-whole-file" "$work/input" "$work/output"
    cmp "$work/input" "$work/output"

    ./helio build doc/examples/io/process_exit_status.hlo -o "$work/status"
    "$work/status" || printf '%s\n' "$?"
    "$work/status" immediate || printf '%s\n' "$?"
)
```

## Math

| Program | Demonstrates |
| --- | --- |
| [integer_math_helpers.hlo](math/integer_math_helpers.hlo) | `import math;` and every integer helper, including `isqrt`, `gcd`, and `lcm`. |
| [float_math_and_constants.hlo](math/float_math_and_constants.hlo) | Every floating-point math function, including `clamp_float`, and the `PI` and `E` constants. |
| [named_arguments_in_math.hlo](math/named_arguments_in_math.hlo) | Named arguments to math helpers, math constants as defaults, and formatted results. |

## Modules

| Program | Demonstrates |
| --- | --- |
| [main.hlo](modules/main.hlo) | A relative import, qualified `pub func` call, and construction of a qualified `pub struct`. |
| [math_utils.hlo](modules/math_utils.hlo) | The exported function and value struct consumed by `main.hlo`. |
| [generic_main.hlo](modules/generic_main.hlo) | Import a public generic value struct and a generic function. |
| [generic_box.hlo](modules/generic_box.hlo) | The exported generic declarations consumed by `generic_main.hlo`. |

## Algorithms

| Program | Demonstrates |
| --- | --- |
| [primality_by_trial_division.hlo](algorithms/primality_by_trial_division.hlo) | Primality testing with a trial divisor bounded by `isqrt`. |
| [sieve_of_eratosthenes.hlo](algorithms/sieve_of_eratosthenes.hlo) | Listing primes with a mutable arena buffer and a read-only view. |
