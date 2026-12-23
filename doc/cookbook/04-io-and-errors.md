# 04 · I/O and recoverable errors

Helio programs start in `func main()` or `func main() -> int`. A normal void
main returns process status 0. An integer main result, or `exit_code(n)`, is
reduced modulo 256. I/O builtins operate on primitive values and whole files.

## Print and receive command-line arguments

`print(value)` writes no newline; `println(value)` adds one. Both accept an
`int`, `float`, `bool`, or `string`. `arg_count()` excludes the executable
name and `arg_at(i)` returns a zero-based argument; invalid indices trap.
`helio run` supplies no program arguments, so build an executable when you
need them. The [printing](../examples/io/printing_to_stdout.hlo) and
[arguments](../examples/io/command_line_arguments.hlo) examples demonstrate
both forms.

## Read and write an entire file

`read_file(path)` returns a byte string. `write_file(path, text)` creates or
truncates the target and writes every byte, including embedded NUL bytes.
Path errors, allocation failures, and I/O failures trap and exit with status
1. Relative paths use the native process working directory. Helio does not yet
provide streaming files or standard input.

Run [copy_whole_file.hlo](../examples/io/copy_whole_file.hlo) from a temporary
directory; it shows argument validation and binary-safe copying.

## Represent an expected absence or failure

Use `option[T]` when a value might not exist and `result[T, E]` when callers
need a reason. Construct variants with `tag`, then use `match` to handle every
case. A match can run statements or produce a value. A payload arm introduces
a local binding for its value.

The [optional lookup](../examples/recoverable-errors/option_value_or_absence.hlo)
and [result example](../examples/recoverable-errors/result_success_and_error.hlo)
are the best starting points. The [nested tag example](../examples/recoverable-errors/nested_tags_and_scoped_payloads.hlo)
shows nested values and an arena-backed payload.

## Know the difference between errors and traps

Type mistakes, unknown names, bad calls, invalid moves, and invalid syntax are
compile errors with a source span; C is never invoked. A checked array index,
division by zero, I/O failure, or allocation failure is a runtime trap. Use
`option` and `result` for outcomes your program expects to handle. See
[Chapter 07](07-c99-and-debugging.md) for diagnostics and the complete
[builtin reference](../builtins-reference.md) for I/O behavior.

