# 04 · I/O and recoverable errors

Helio programs start in `func main()` or `func main() -> int`. A normal void
main returns process status 0. An integer main result, or `exit_code(n)`, is
reduced modulo 256. I/O builtins operate on primitive values, standard streams,
and binary files.

## Print and receive command-line arguments

`print(value)` writes no newline; `println(value)` adds one. `eprint` and
`eprintln` provide the same formatting on stderr. All four accept an `int`,
`float`, `bool`, or `string`. `read_line()` returns `some(line)` for each stdin
line and `none` at EOF. `arg_count()` excludes the executable name and
`arg_at(i)` returns a zero-based argument; invalid indices trap.
`helio run` supplies no program arguments, so build an executable when you
need them. The [printing](../examples/io/printing_to_stdout.hlo) and
[arguments](../examples/io/command_line_arguments.hlo) examples demonstrate
both forms.

## Read and write an entire file

`read_file(path)` returns a byte string. `write_file(path, text)` creates or
truncates the target and writes every byte, including embedded NUL bytes.
Path errors, allocation failures, and I/O failures trap and exit with status
1. Relative paths use the native process working directory.

Run [copy_whole_file.hlo](../examples/io/copy_whole_file.hlo) from a temporary
directory; it shows argument validation and binary-safe copying.

## Stream a file incrementally

`file_open_read(path)` returns a reader identifier. `file_open_write(path)`
creates or truncates an output file, and `file_open_append(path)` appends to an
existing file or creates it. Call `file_read_line(reader)` until it returns
`none`, use `file_write(writer, text)` for byte strings, and finish each handle
with `file_close(handle)`. Lines remove `\n` only; embedded NUL bytes and a
final unterminated line are preserved. A handle used after close, opened in the
wrong direction, or encountering an I/O failure traps.

Run [streaming_files.hlo](../examples/io/streaming_files.hlo) from a temporary
directory to copy a text-like stream without reading the full file into memory.

## Represent an expected absence or failure

Not every operation can produce a useful value. Instead of using a special
integer such as `-1` to signal failure, Helio provides two tagged types:

| Type | Possible values | When to use it |
| --- | --- | --- |
| `option[T]` | `some(T)` or `none` | A value might not exist. |
| `result[T, E]` | `ok(T)` or `err(E)` | An operation succeeds or gives a reason for failure. |

`T` is the type of the useful value. `E` is the type of the error, for example
a `string` describing the problem. `none` is a variant of an option, not a
general-purpose null value. Construct variants with `tag`, then use `match`
to handle both possibilities. The payload binding is available inside its arm.

```helio
func lookup(index: int) -> option[string] {
    val names = ["Ada", "Grace"];
    if index < 0 || index >= names.len {
        return tag option[string].none();
    }
    tag option[string].some(names[index]);
}

func main() {
    val found: option[string] = lookup(1);
    match found {
        some(name) { println(name); }
        none { println("not found"); }
    }
}
```

```text
Grace
```

## Inspect and parse text

`parse_int` and `parse_float` convert text to numeric values when possible.
They return `option[int]` and `option[float]` rather than crashing on invalid
input. A `match` lets the caller choose what to do when parsing fails.

```helio
func main() {
    match parse_int("-42") {
        some(value) { println(value); }
        none { println("not an integer"); }
    }
    match parse_int("hello") {
        some(value) { println(value); }
        none { println("not an integer"); }
    }
}
```

```text
-42
not an integer
```

For byte-level text inspection, `text_byte(text, index)` returns `option[int]`
and `text_slice(text, start, end)` returns `option[string]`. Unlike array
indexing, these operations return `none` when their bounds are invalid.
See [text inspection and parsing](../examples/basics/text_inspection_and_parsing.hlo)
and the [tagged types reference](../reference/types/tagged-types.md).

The [optional lookup](../examples/recoverable-errors/option_value_or_absence.hlo)
and [result example](../examples/recoverable-errors/result_success_and_error.hlo)
are the best starting points. The [nested tag example](../examples/recoverable-errors/nested_tags_and_scoped_payloads.hlo)
shows nested values and an arena-backed payload.

## Return failures early with `?`

When a helper only continues on success, postfix `?` unwraps `some` or `ok`.
If the value is `none` or `err`, it returns immediately from the current
function. An `option` helper can propagate into another `option` helper. A
`result` helper can propagate into another `result` helper when their error
payload types match; their success payload types may differ.

Use `? else return value` when the caller wants to translate failure into an
explicit result. The fallback is a normal return: it is type-checked against
the enclosing function and performs the same arena cleanup as `return`.

```helio
func doubled(text: string) -> option[int] {
    val number = parse_int(text)?;
    tag option[int].some(number * 2);
}

func report(text: string) -> result[string, string] {
    val number = parse_int(text)? else return tag result[string, string].err("not a number");
    tag result[string, string].ok("count: $number");
}

func main() {
    match doubled("5") {
        some(value) { println(value); }
        none { println("no number"); }
    }
    match doubled("five") {
        some(value) { println(value); }
        none { println("no number"); }
    }
    match report("3") {
        ok(message) { println(message); }
        err(message) { println(message); }
    }
    match report("three") {
        ok(message) { println(message); }
        err(message) { println(message); }
    }
}
```

```text
10
no number
count: 3
not a number
```

The operand is evaluated once. If it carries an owned payload, extracting it
moves the tagged value; do not use that binding after `?`. This is structured
return control flow, not an exception mechanism.

## Know the difference between errors and traps

Type mistakes, unknown names, bad calls, invalid moves, and invalid syntax are
compile errors with a source span; C is never invoked. A checked array index,
division by zero, I/O failure, or allocation failure is a runtime trap. Use
`option` and `result` for outcomes your program expects to handle. See
[Chapter 07](07-c99-and-debugging.md) for diagnostics and the complete
[builtin reference](../reference/builtins/README.md) for I/O behavior.

