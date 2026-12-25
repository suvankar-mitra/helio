# 04 · I/O and recoverable errors

Helio programs start in `func main()` or `func main() -> int`. A normal void
main returns process status 0. An integer main result, or `exit_code(n)`, is
reduced modulo 256. I/O builtins operate on primitive values, standard streams,
and binary files.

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

### Choose `option` or `result`

An option answers "is there a value?" A result answers "did this operation
succeed, and if not, why?" Both are ordinary typed values. The *tag* is the
variant name; the *payload* is the value carried by that variant. Neither is
a thrown exception. `match` exposes the payload only in the applicable arm.

The following function may divide two integers, or return a message explaining
why it cannot. `match` can be an expression as well as a statement, just like
the `if` expressions you learned in Chapter 02.

```helio
func divide(a: int, b: int) -> result[int, string] {
    if b == 0 {
        return tag result[int, string].err("division by zero");
    }
    tag result[int, string].ok(a / b);
}

func describe(value: result[int, string]) -> string {
    match value {
        ok(number) { "answer: $number"; }
        err(reason) { "error: $reason"; }
    };
}

func main() {
    println(describe(divide(12, 3)));
    println(describe(divide(12, 0)));
}
```

```text
answer: 4
error: division by zero
```

The `match` is *exhaustive*: it handles every variant of the supplied type.
The compiler rejects a missing `err` or `ok` arm, missing `some` or `none`,
and wrong payload types. For a value-producing match, the arms that continue
must produce the same type. This means a caller cannot accidentally read a
success payload from an error or an absent option. The divide example handles
zero explicitly; signed integer overflow remains a checked runtime trap.

### Represent more than two possible states

Sometimes a successful operation still might not yield data. A sensor query,
for example, could succeed with a measurement, succeed with no reading, or fail
because the sensor is unavailable. Use `result[option[int], string]`: the
inner option describes the reading, while the outer result describes whether
the query succeeded.

```helio
func show(reading: result[option[int], string]) {
    match reading {
        ok(optional) {
            match optional {
                some(value) { println("reading: $value"); }
                none { println("no reading"); }
            }
        }
        err(message) { println(message); }
    }
}

func main() {
    show(tag result[option[int], string].ok(tag option[int].some(7)));
    show(tag result[option[int], string].ok(tag option[int].none()));
    show(tag result[option[int], string].err("sensor unavailable"));
}
```

```text
reading: 7
no reading
sensor unavailable
```

The outer match checks success versus failure. Only the success arm has an
option payload, so that is where the inner match belongs. The [nested tag example](../examples/recoverable-errors/nested_tags_and_scoped_payloads.hlo)
also shows arena-backed payloads, which you will learn about in Chapter 05.

## Print and receive command-line arguments

`print(value)` writes no newline; `println(value)` adds one. `eprint` and
`eprintln` provide the same formatting on stderr. All four accept an `int`,
`float`, `bool`, or `string`. `read_line()` returns `some(line)` for each stdin
line and `none` at the end of input (EOF). `arg_count()` excludes the executable name and
`arg_at(i)` returns a zero-based argument; invalid indices trap.
`helio run` supplies no program arguments, so build an executable when you
need them. The [printing](../examples/io/printing_to_stdout.hlo) and
[arguments](../examples/io/command_line_arguments.hlo) examples demonstrate
both forms.

### Standard output and standard error

Think of a terminal program as having three streams: input (`stdin`), ordinary
output (`stdout`), and diagnostics (`stderr`). The last two may appear in the
same terminal, but they are independent: a shell can redirect them to different
files. Use `print` when you want to keep writing on the same line and `println`
when you want to finish it.

```helio
func main() {
    print("Count: ");
    println(3);
    println("Done");
}
```

```text
Count: 3
Done
```

### Read input one line at a time

The result of `read_line()` is an `option[string]`. Use `match` to distinguish
an actual line (including an empty one) from the end of input. This example
echoes each line to stdout and sends a message separately to stderr. Save the
following complete program as `echo.hlo` or use the equivalent
[standard streams example](../examples/io/standard_streams.hlo).

```
func main() {
    for true {
        match read_line() {
            some(line) {
                println(line);
                eprint("stderr: ");
                eprintln(line);
            }
            none { break; }
        }
    }
}
```

You can type into it interactively, ending input with Ctrl-D on a POSIX
terminal, or supply a known input from the shell. The pipe below sends two
lines to the program; stdout and stderr are displayed separately using
temporary files.

```sh
(
    set -eu
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    printf 'hello\nworld\n' | ./helio run doc/examples/io/standard_streams.hlo \
        > "$work/stdout" 2> "$work/stderr"
    cat "$work/stdout"
    cat "$work/stderr"
)
```

```text
hello
world
stderr: hello
stderr: world
```

The shell uses `>` for stdout and `2>` for stderr. `read_line` removes the line
ending newline, so `println` adds it back. An empty input line is still
`some("")`; `none` means clean end of input. Read failure is a runtime trap,
not clean EOF.

### Pass arguments and return process status

Command-line arguments arrive as strings, even if they look like numbers.
The following source is the core of the [arguments example](../examples/io/command_line_arguments.hlo).

```helio
func main() {
    val count = arg_count();
    println("arguments: $count");
    for i in 0..count {
        println("$i: [${arg_at(i)}]");
    }
}
```

```text
arguments: 0
```

The recipe runs without arguments. Now build the executable and pass two
arguments, one containing a space and one empty. Quotes are interpreted by the
shell; the quotes themselves are not passed to Helio.

```sh
(
    set -eu
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    ./helio build doc/examples/io/command_line_arguments.hlo -o "$work/args"
    "$work/args" "Helio world" ""
)
```

```text
arguments: 2
0: [Helio world]
1: []
```

An exit status is a small number reported to the calling shell, separate from
stdout. Conventionally `0` means success; nonzero values mean some other
outcome. Try the [process exit status example](../examples/io/process_exit_status.hlo):

```sh
./helio run doc/examples/io/process_exit_status.hlo; printf 'status: %s\n' "$?"
```

```text
Returning status 3 from main.
status: 3
```

Returning an integer from `main` finishes normally; `exit_code(n)` exits
immediately. Validate argument counts before indexing; for example, a program
requiring exactly one argument can print usage to stderr and return a nonzero
status if `arg_count() != 1`.

## Read and write an entire file

`read_file(path)` returns a byte string. `write_file(path, text)` creates or
truncates the target and writes every byte, including embedded NUL bytes.
Path errors, allocation failures, and I/O failures trap and exit with status
1. Relative paths use the native process working directory.

Run [copy_whole_file.hlo](../examples/io/copy_whole_file.hlo) from a temporary
directory; it shows argument validation and binary-safe copying.

An entire-file read is simple when the contents are small enough to keep in
memory. The following program shows the three steps: validate two paths,
read the input bytes, and write them to the destination.

```
func main() {
    if arg_count() != 2 {
        println("Usage: copy-whole-file INPUT OUTPUT");
        return;
    }
    val contents = read_file(arg_at(0));
    write_file(arg_at(1), contents);
    println("File copied.");
}
```

Run this exact example safely on disposable files. `cmp` confirms that even
the embedded zero byte is preserved.

```sh
(
    set -eu
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    printf 'hello\000Helio\n' > "$work/input"
    ./helio build doc/examples/io/copy_whole_file.hlo -o "$work/copy"
    "$work/copy" "$work/input" "$work/output"
    cmp "$work/input" "$work/output"
    printf 'Bytes are identical.\n'
)
```

```text
File copied.
Bytes are identical.
```

`write_file` replaces the destination contents, so do not experiment with a
path containing data you wish to keep. Missing files and other I/O failures
currently trap; the standard library does not yet offer a general filesystem
API for listing directories, deleting files, or checking whether paths exist.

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

### Process lines and append output

A stream identifier represents an open file. Keep track of it until you close
it; it is not the file's contents. Open once, read a line, process it, repeat
until end-of-file, and close. The existing streaming recipe does exactly that:

```
func main() {
    if arg_count() != 2 {
        eprintln("Usage: streaming-files INPUT OUTPUT");
        exit_code(2);
    }
    val input = file_open_read(arg_at(0));
    val output = file_open_write(arg_at(1));
    for true {
        match file_read_line(input) {
            some(line) {
                file_write(output, line);
                file_write(output, "\n");
            }
            none { break; }
        }
    }
    file_close(input);
    file_close(output);
}
```

```sh
(
    set -eu
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    printf 'first\nsecond' > "$work/input"
    ./helio build doc/examples/io/streaming_files.hlo -o "$work/copy"
    "$work/copy" "$work/input" "$work/output"
    cat "$work/output"
)
```

```text
first
second
```

The final input line did not have a newline; the copy adds one because the
program explicitly writes `"\n"` after every line. Unlike the whole-file
example, this is not necessarily an exact binary copy. Streaming avoids
reading the entire file at once. Here each line is used only during its
iteration, so Helio releases the line storage before reading the next
line. A single very long line can still require a large allocation.

To append instead of replacing a file, open it with `file_open_append`, write
the new bytes, and close it. Save this independent program as `append.hlo`
and build it to pass a destination argument:

```
func main() {
    if arg_count() != 1 { exit_code(2); }
    val file = file_open_append(arg_at(0));
    file_write(file, "new entry\n");
    file_close(file);
}
```

For example, if the file initially holds `old entry` followed by a newline,
it will hold both lines afterward. The stream routines do not automatically
append newline characters; they write exactly the bytes you give them. For
all modes and failures, consult the [file builtins](../reference/builtins/README.md).

## Inspect and parse text

### Parse whole numbers

Use [`parse_int`](../reference/builtins/parse-int.md) when you have text
such as a ticket count. It reads the entire string as a decimal integer.
A leading `+` or `-` is allowed. Spaces, fractions, trailing units and values
outside the signed 64-bit range produce `none`.

The result has type `option[int]`. Match it first. Inside `some(count)`
you can use `count` in arithmetic. Then check the rules of your application.
A negative number parses successfully even if you cannot sell negative tickets.
You can also call it as `text.parse_int` or `text.parse_int()`; both return the
same `option[int]` as `parse_int(text)`.

```helio
func tickets(text: string) {
    match text.parse_int() {
        some(count) {
            if count < 0 { println("negative count"); }
            else { println("tickets: $count"); }
        }
        none { println("enter a whole number"); }
    }
}

func main() {
    tickets("+03");
    tickets("0");
    tickets("-1");
    tickets("3px");
}
```

```text
tickets: 3
tickets: 0
negative count
enter a whole number
```

Zero is a valid count. Using it as a fallback for every failure would hide
a typing mistake. Try `" 3"` and `"3.0"` to see why the whole string matters.

### Parse measurements

Use [`parse_float`](../reference/builtins/parse-float.md) for fractional
values or scientific notation. A length of `"1.25e2"` metres is 125 metres
because the exponent scales 1.25 by 100. Keep the unit out of the input.
`text.parse_float` and `text.parse_float()` are equivalent to
`parse_float(text)`. In every form, match the result before using the number.

```helio
func centimetres(text: string) {
    match text.parse_float {
        some(metres) { println(metres * 100.0); }
        none { println("invalid length"); }
    }
}

func main() {
    centimetres("2.5");
    centimetres("1.25e2");
    centimetres("2.5m");
}
```

```text
250
12500
invalid length
```

The multiplier is `100.0` because both operands must be floats.
Whitespace, overflow, underflow and non-finite inputs also yield `none`.
Use [numeric conversion](01-basics-and-ergonomics.md#convert-between-integers-and-floats)
when you already have a number.

### Read a count from the terminal

Save this program as `tickets.hlo`. The outer match checks whether a line
arrived. The inner match in `tickets` checks what that line means. An empty
line reaches the parser, while the end of input stops the loop.

```
func tickets(text: string) {
    match parse_int(text) {
        some(n) {
            if n < 0 { println("negative count"); }
            else { println("tickets: $n"); }
        }
        none { println("enter a whole number"); }
    }
}

func main() {
    for true {
        match read_line() {
            some(line) { tickets(line); }
            none { break; }
        }
    }
}
```

```sh
printf '2\n\n-1\n0\n' | ./helio run tickets.hlo
```

```text
tickets: 2
enter a whole number
negative count
tickets: 0
```

### Inspect bytes and slice text

For byte-level text inspection, `text_byte(text, index)` returns `option[int]`
and `text_slice(text, start, end)` returns `option[string]`. Unlike array
indexing, these operations return `none` when their bounds are invalid.
See [text inspection and parsing](../examples/basics/text_inspection_and_parsing.hlo)
and the [tagged types reference](../reference/types/tagged-types.md).

Look up one byte and extract
a half-open substring. A byte lookup returns
its numeric byte value, not a one-character string. The slice includes its
start and excludes its end.

```helio
func main() {
    val text = "Helio";
    println(text.len);
    match text_byte(text, 0) {
        some(byte) { println(byte); }
        none { println("no byte"); }
    }
    match text_slice(text, 1, 4) {
        some(part) { println(part); }
        none { println("invalid slice"); }
    }
    match text_slice(text, 1, 9) {
        some(part) { println(part); }
        none { println("invalid slice"); }
    }
}
```

```text
5
72
eli
invalid slice
```

Helio strings hold bytes, including embedded NUL bytes. `text.len` counts
bytes, not necessarily human-visible characters. A slice can split a Unicode
encoding; there is no higher-level Unicode character operation here.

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

### Propagate a result from one function to another

When a helper calls another fallible operation, `?` lets the helper continue
with the success payload or return the original error. A caller at the boundary
of your program can then decide how to present the failure.

```helio
func read_count(text: string) -> result[int, string] {
    val count = parse_int(text)? else return tag result[int, string].err("invalid count");
    tag result[int, string].ok(count);
}

func count_message(text: string) -> result[string, string] {
    val count = read_count(text)?;
    tag result[string, string].ok("received $count");
}

func show(value: result[string, string]) {
    match value {
        ok(message) { println(message); }
        err(reason) { println(reason); }
    }
}

func main() {
    show(count_message("12"));
    show(count_message("twelve"));
}
```

```text
received 12
invalid count
```

Notice that the successful payload changes from `int` to `string`, while the
error payload is `string` in both functions. The unsuccessful path of
`count_message` skips its final expression entirely. See
[fallible propagation](../reference/concepts/fallible-propagation.md) for the
complete rules.

## Know the difference between errors and traps

Type mistakes, unknown names, bad calls, invalid moves, and invalid syntax are
compile errors with a source span; C is never invoked. A checked array index,
division by zero, I/O failure, or allocation failure is a runtime trap. Use
`option` and `result` for outcomes your program expects to handle. See
[Chapter 07](07-c99-and-debugging.md) for diagnostics and the complete
[builtin reference](../reference/builtins/README.md) for I/O behavior.

## Practice

- Read measurements until the end of input. Print centimetres for valid lines and count invalid lines separately.

- Build the arguments program and try zero, one, and several arguments.
- Write a function returning `option[int]` for a checked array lookup.
- Write a function returning `result[int, string]` for a parsed, nonnegative
  count. Distinguish invalid text from a negative number and handle both with
  exhaustive matching.
- Adapt the streaming program to count lines, then close the file before
  printing the count.

