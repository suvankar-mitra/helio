# Helio builtin reference

The [builtin registration table](../stage0/checker.c), the
[Helio checker](../compiler/checker.hlo), the [C emitter](../stage0/codegen.c)
and the [C99 runtime](../runtime/helio_rt.h) define this inventory. Stage 0
and the hosted compiler expose the same functions to ordinary programs.

- [Core builtins](#core-builtins) are always available.
- [C math builtins](#c-math-builtins) require `import math;`.
- [Helio math functions](#helio-math-functions) come from the same import
  and are ordinary Helio declarations.
- [Internal builtins](#internal-builtins) belong to the compiler or math
  implementation.

Native builtins take positional arguments only. Their registered parameters
have types and no callable names. The labels in the signatures describe
positions, using the C parameter names where available. The `|` notation,
`T`, and `lexical arena name` describe checker rules and are not Helio type
syntax. A runtime trap prints an error to stderr and exits with status 1.

## Core builtins

### Arena-backed buffers

**Signatures.** `buffer_new(arena) -> owned[buffer]`,
`buffer_with_capacity(arena, capacity: int) -> owned[buffer]`,
`buffer_len(buffer) -> int`, `buffer_capacity(buffer) -> int`,
`buffer_clear(buffer)`, `buffer_pop(buffer) -> int`, `buffer_push(buffer, byte: int)`,
`buffer_append(buffer, text: string)`, and `buffer_string(buffer) -> string`.

Buffers are mutable move-only handles allocated in their explicit lexical arena.
Their operation arguments borrow the handle, so appending and querying do not
move it. Growth allocates replacement storage in the same arena; all backing
allocations are reclaimed when that arena exits. `buffer_push` accepts only
`0..255` (bad integer literals are compile errors; bad dynamic values trap).
`buffer_pop` removes and returns the final byte, and traps if the buffer is
empty.
`buffer_string` makes an immutable runtime-owned copy: it remains valid after
the buffer is changed or its arena exits.

Each example is a standalone source file. Run the file I/O examples in a
temporary working directory because they create or replace the named files.
The [I/O examples](examples/README.md#input-output-and-process-status) include
commands for inspecting arguments, copying a binary file, and checking exit
statuses. See [arenas, ownership, and views](examples/README.md#arenas-ownership-and-views)
for complete programs using `alloc` and `slice`.

### `print`

**Signature.** `print(value: int | float | bool | string) -> void`

**Summary.** Writes one primitive value to stdout with no trailing newline.

**Behavior and edge cases.** Integers use signed decimal, floats use C `%.17g`, and
booleans print as `true` or `false`. Strings are written by byte count, including
embedded NULs. An empty string writes zero bytes. Void and aggregate or scoped values
are rejected. The string write checks for a short write and traps. Numeric and boolean
output helpers do not check their C I/O return values.

**Example**

```helio
func main() {
    print("Helio");
    println("!"); // stdout: Helio!\n
}
```

### `println`

**Signature.** `println(value: int | float | bool | string) -> void`

**Summary.** Writes one primitive value to stdout, followed by a newline.

**Behavior and edge cases.** Accepts and formats the same values as `print`. It requires
exactly one argument. `println("")` writes just the newline. The runtime calls `putchar`
for the newline without checking its result.

**Example**

```helio
func main() {
    println(true); // stdout: true\n
}
```

### `eprint` and `eprintln`

**Signatures.** `eprint(value: int | float | bool | string) -> void` and
`eprintln(value: int | float | bool | string) -> void`

**Summary.** Write one primitive value to stderr, without or with a trailing
newline respectively. Formatting and embedded-NUL behavior match `print` and
`println`; stdout is untouched.

### `read_line`

**Signature.** `read_line() -> option[string]`

**Summary.** Reads the next line from stdin. It returns `some(line)` when data
is available and `none` at clean EOF. The terminating `\n` is removed; all
other bytes, including embedded NULs, a preceding `\r`, and a final line with
no newline, are preserved. A stdin read failure traps.

**Example**

```helio
func main() {
    for true {
        match read_line() {
            some(line) { println(line); }
            none { break; }
        }
    }
}
```

### `read_file`

**Signature.** `read_file(path: string) -> string`

**Summary.** Reads a whole file in binary mode and returns its bytes as a string.

**Behavior and edge cases.** The input must support seeking to its end and back. An
empty file returns `""`. The runtime preserves NULs in contents, rejects NULs in paths,
and traps on open, seek, size, short-read, allocation, or close failure. Relative paths
resolve from the program's working directory. The returned storage lives until process
exit.

**Example**

```helio
func main() {
    write_file("read-example.txt", "Helio");
    println(read_file("read-example.txt")); // stdout: Helio\n
}
```

### `write_file`

**Signature.** `write_file(path: string, content: string) -> void`

**Summary.** Creates or truncates the target in binary mode and writes the content bytes.

**Behavior and edge cases.** Writes all bytes, including embedded NULs. Empty content
leaves a zero-byte file. Paths containing a NUL are rejected. Open, short-write, or
close failure traps. An error can leave the file truncated or partially written.
Relative paths resolve from the program's working directory.

**Example**

```helio
func main() {
    write_file("write-example.txt", "hello"); // file bytes: hello
    println(read_file("write-example.txt")); // stdout: hello\n
}
```

### Streaming file builtins

**Signatures.** `file_open_read(path: string) -> int`,
`file_open_write(path: string) -> int`, `file_open_append(path: string) -> int`,
`file_read_line(file: int) -> option[string]`,
`file_write(file: int, content: string) -> void`, and
`file_close(file: int) -> void`.

**Summary.** These functions provide binary file streams for inputs too large
or inconvenient to load at once. A stream identifier is returned by an open
call and must be passed unchanged to the matching operations. Opened streams
are closed automatically at process exit, but `file_close` is required to
surface close/flush failures deterministically; using a closed identifier or
performing the wrong operation traps.

**Behavior and edge cases.** `file_open_read` reads existing files. `file_open_write`
creates or truncates a file, and `file_open_append` creates a file when needed
and appends otherwise. `file_read_line` has the same semantics as `read_line`:
it removes one trailing newline, returns `none` at EOF, and preserves all
other bytes. `file_write` writes exactly the supplied string bytes, including
embedded NULs. Paths reject embedded NULs and every runtime I/O failure traps.

**Example**

```helio
func main() {
    val input = file_open_read("input.txt");
    val output = file_open_write("output.txt");
    for true {
        match file_read_line(input) {
            some(line) { file_write(output, line + "\n"); }
            none { break; }
        }
    }
    file_close(input);
    file_close(output);
}
```

### `arg_count`

**Signature.** `arg_count() -> int`

**Summary.** Returns the number of arguments supplied to the native program, excluding
its executable name.

**Behavior and edge cases.** It returns zero when no arguments are supplied. `helio run`
invokes the program without extra arguments. To pass arguments, build the executable and
invoke it directly.

**Example**

```helio
func main() {
    println(arg_count()); // stdout: 0\n when invoked without arguments
}
```

### `arg_at`

**Signature.** `arg_at(index: int) -> string`

**Summary.** Returns the argument at a zero-based index, excluding the executable name.

**Behavior and edge cases.** Negative indices and indices greater than or equal to
`arg_count()` trap. An explicitly empty argument returns `""`. Build the example and
invoke its executable with `Helio` as its first argument to see the example output.

**Example**

```helio
func main() {
    if arg_count() > 0 {
        println(arg_at(0)); // stdout: Helio\n with first argument Helio
    }
}
```

### `exit_code`

**Signature.** `exit_code(code: int) -> void`

**Summary.** Terminates the native process immediately with the low eight bits of `code`.

**Behavior and edge cases.** For example, 258 gives status 2 and −1 gives status 255.
Runtime cleanup registered with `atexit` frees active arenas and runtime-owned
allocations. Later statements do not execute. The static result type is `void`, and the
call alone does not satisfy non-void return-path checking.

**Example**

```helio
func main() {
    exit_code(258); // exit status: 2, stdout: empty
}
```

### Text inspection and parsing

`string.len` returns the number of bytes in a string, including embedded NUL
bytes. It is an `int`; strings too large for an `int` trap. Helio does not
have a `byte` type: byte access yields an `int` in `0..255`.

#### `text_byte`

**Signature.** `text_byte(text: string, index: int) -> option[int]`

**Summary.** Safely reads one byte at a zero-based index.

**Behavior and edge cases.** It returns `some(value)` for `0 <= index <
text.len` and `none` for negative or one-past-end indices. It never traps for
an invalid index and preserves embedded NUL as the integer `0`.

#### `text_slice`

**Signature.** `text_slice(text: string, start: int, end: int) -> option[string]`

**Summary.** Safely borrows the byte interval `[start, end)`.

**Behavior and edge cases.** It returns `some(part)` only when `0 <= start <=
end <= text.len`; equal endpoints produce `some("")`. Invalid endpoints return
`none`, without reading outside the source string. The borrowed result need not
be NUL-terminated and remains valid as long as its source string does.

#### `parse_int` and `parse_float`

**Signatures.** `parse_int(text: string) -> option[int]` and
`parse_float(text: string) -> option[float]`

**Summary.** Parse a complete decimal numeric string without trapping on bad
input.

**Behavior and edge cases.** Both return `none` for empty text, whitespace,
embedded NUL, trailing garbage, and values outside the destination range.
`parse_int` accepts an optional leading `+` or `-` followed by decimal digits
only. `parse_float` uses C99 decimal floating syntax but rejects non-finite,
overflowing, and underflowing results. Callers must handle `some` and `none`
with an exhaustive `match`.

**Example**

```helio
func main() {
    match parse_int("42") {
        some(value) { println(value); }
        none { println("invalid integer"); }
    }
}
```

### `alloc`

**Signature.** `alloc(arena_name: lexical arena name, count: int, initial: T) -> owned[T]`

**Summary.** Allocates space for `count` elements in a lexical arena or an `arena`
function parameter and initializes each with a copy of `initial`.

**Behavior and edge cases.** The first argument must be an arena name in scope, including
a non-owning arena capability parameter. `T` is
inferred from the initializer and must be a non-void value type. The initializer
evaluates once even for a count of zero. Zero gives an empty handle. A negative count, a
byte size exceeding `SIZE_MAX`, or allocation failure traps. The result supports `.len`
and checked indexing. Use a `var` handle to write elements. The storage survives moves
of the handle and is freed with the arena.

**Example**

```helio
func main() {
    arena scratch {
        val data = alloc(scratch, 2, 7);
        println(data[1]); // stdout: 7\n
    }
}
```

### `slice`

**Signature.** `slice(buffer: owned[T] | view[T], start: int, end: int) -> view[T]`

**Summary.** Creates a read-only view over the half-open interval `[start, end)` without
copying elements.

**Behavior and edge cases.** Requires `0 <= start <= end <= buffer.len`. Invalid
endpoints trap. Equal endpoints, including at `.len`, produce an empty view. Indices in
the result are relative to `start`. Slicing does not move an owned handle. Views observe
backing writes and remain subject to the arena's lifetime and the checker's scope-depth
rules.

**Example**

```helio
func main() {
    arena scratch {
        var data = alloc(scratch, 3, 0);
        data[1] = 9;
        val middle = slice(data, 1, 2);
        println(middle[0]); // stdout: 9\n
    }
}
```

## C math builtins

The compiler wires these directly to C99 `math.h` through
[the math bridge](../runtime/helio_math.h). Arguments are strictly `float`
and results are `float`. The bridge does not translate libm domain or
range errors to Helio traps. The platform determines IEEE special results,
precision, and error handling. The driver adds `-lm`, and independent
compilation of emitted C that calls these functions needs the math library
on platforms that link it separately.

The import also exposes `PI` and `E` as float constants. They are
unqualified values and may be shadowed by local bindings.
The [floating-point math example](examples/math/float_math_and_constants.hlo)
uses all eight C math builtins, both constants, and `clamp_float`.

### `sqrt`

**Signature.** `sqrt(x: float) -> float`

**Summary.** Returns the nonnegative square root of a float.

**Behavior and edge cases.** Negative finite inputs such as `-1.0` can yield NaN under
the supported platform math libraries. On those platforms `sqrt(-0.0)` preserves
negative zero and positive infinity is returned unchanged.

**Example**

```helio
import math;

func main() {
    println(sqrt(81.0)); // stdout: 9\n
}
```

### `floor`

**Signature.** `floor(x: float) -> float`

**Summary.** Returns the greatest integral-valued float less than or equal to `x`.

**Behavior and edge cases.** Rounds toward negative infinity. For example,
`floor(-2.25)` is `-3.0`. The platform routine handles IEEE special values.

**Example**

```helio
import math;

func main() {
    println(floor(-2.25)); // stdout: -3\n
}
```

### `ceil`

**Signature.** `ceil(x: float) -> float`

**Summary.** Returns the least integral-valued float greater than or equal to `x`.

**Behavior and edge cases.** Rounds toward positive infinity. For example, `ceil(-2.25)`
is `-2.0`. A negative input between −1 and 0 can produce negative zero on the supported
platforms.

**Example**

```helio
import math;

func main() {
    println(ceil(-2.25)); // stdout: -2\n
}
```

### `round`

**Signature.** `round(x: float) -> float`

**Summary.** Returns the nearest integral-valued float, rounding halfway cases away from zero.

**Behavior and edge cases.** For example, `-2.5` rounds to `-3.0` and `2.5` to `3.0`.
The result remains a `float`. Supported platform libraries preserve a negative zero
result for a small negative input such as `-0.25`.

**Example**

```helio
import math;

func main() {
    println(round(-2.5)); // stdout: -3\n
}
```

### `sin`

**Signature.** `sin(x: float) -> float`

**Summary.** Returns the sine of an angle in radians.

**Behavior and edge cases.** Finite results use platform libm precision. The tests
exercise `sin(-0.0)` preserving its sign and `sin` of infinity producing NaN.

**Example**

```helio
import math;

func main() {
    println(sin(0.0)); // stdout: 0\n
}
```

### `cos`

**Signature.** `cos(x: float) -> float`

**Summary.** Returns the cosine of an angle in radians.

**Behavior and edge cases.** Finite results use platform libm precision. The checker
does not constrain the input range. A non-finite argument is handled by libm.

**Example**

```helio
import math;

func main() {
    println(cos(0.0)); // stdout: 1\n
}
```

### `pow`

**Signature.** `pow(base: float, exponent: float) -> float`

**Summary.** Raises `base` to `exponent` using platform libm.

**Behavior and edge cases.** The compiler does no domain or overflow check on the call.
For example, the supported platforms yield positive infinity for `pow(2.0, 1024.0)`,
negative infinity for `pow(-0.0, -3.0)`, and one for a NaN base with zero exponent.

**Example**

```helio
import math;

func main() {
    println(pow(2.0, 8.0)); // stdout: 256\n
}
```

### `fabs`

**Signature.** `fabs(x: float) -> float`

**Summary.** Returns the floating-point absolute value.

**Behavior and edge cases.** Uses the C function, which turns negative zero into
positive zero and negative infinity into positive infinity on the tested IEEE platforms.
NaN remains a NaN.

**Example**

```helio
import math;

func main() {
    println(fabs(-2.5)); // stdout: 2.5\n
}
```

## Helio math functions

These functions are supplied by [stdlib/math.hlo](../stdlib/math.hlo).
Their declared parameter names can be used at call sites. See the
[integer helpers](examples/math/integer_math_helpers.hlo) for all seven
integer functions and [named arguments in math](examples/math/named_arguments_in_math.hlo)
for a mix of integer and floating-point calls.

### `abs_int`

**Signature.** `abs_int(x: int) -> int`

**Summary.** Returns the integer magnitude of `x`.

**Behavior and edge cases.** The minimum signed 64-bit integer traps because its
magnitude cannot fit in `int`. Zero returns zero.

**Example**

```helio
import math;

func main() {
    println(abs_int(-7)); // stdout: 7\n
}
```

### `min_int`

**Signature.** `min_int(a: int, b: int) -> int`

**Summary.** Returns the smaller of its two operands.

**Behavior and edge cases.** No arithmetic is performed. Equal operands return the
second, which has the same value.

**Example**

```helio
import math;

func main() {
    println(min_int(7, -4)); // stdout: -4\n
}
```

### `max_int`

**Signature.** `max_int(a: int, b: int) -> int`

**Summary.** Returns the larger of its two operands.

**Behavior and edge cases.** No arithmetic is performed. Equal operands return the
second, which has the same value.

**Example**

```helio
import math;

func main() {
    println(max_int(7, -4)); // stdout: 7\n
}
```

### `clamp_int`

**Signature.** `clamp_int(x: int, low: int, high: int) -> int`

**Summary.** Constrains an integer to the supplied bounds when they are ordered.

**Behavior and edge cases.** Tests `x < low` first, then `x > high`. Equal endpoints
give that common value. Reversed bounds are accepted and follow the same branch order,
so callers should pass ordered bounds.

**Example**

```helio
import math;

func main() {
    println(clamp_int(-2, low: 0, high: 9)); // stdout: 0\n
}
```

### `gcd`

**Signature.** `gcd(a: int, b: int) -> int`

**Summary.** Returns the nonnegative greatest common divisor.

**Behavior and edge cases.** `gcd(0, 0)` is zero. Signs of the inputs do not affect the
result. A mathematical result of 2⁶³ overflows and traps. An input of the minimum signed
integer is allowed when its result fits, for example with `-1` or `12`.

**Example**

```helio
import math;

func main() {
    println(gcd(-42, 18)); // stdout: 6\n
}
```

### `lcm`

**Signature.** `lcm(a: int, b: int) -> int`

**Summary.** Returns the nonnegative least common multiple.

**Behavior and edge cases.** If either argument is zero, returns zero before taking a
gcd. Otherwise divides by the gcd before multiplying and checks ordinary integer
overflow. A magnitude beyond the signed 64-bit maximum traps.

**Example**

```helio
import math;

func main() {
    println(lcm(-21, 6)); // stdout: 42\n
}
```

### `isqrt`

**Signature.** `isqrt(n: int) -> int`

**Summary.** Returns the integer floor of the square root.

**Behavior and edge cases.** A negative argument traps at runtime via the private
`negative_isqrt` helper. The search compares with `n / mid` instead of squaring the
midpoint. The maximum signed input yields `3037000499`.

**Example**

```helio
import math;

func main() {
    println(isqrt(50)); // stdout: 7\n
}
```

### `clamp_float`

**Signature.** `clamp_float(x: float, low: float, high: float) -> float`

**Summary.** Constrains a float to the supplied bounds when the bounds are ordered.

**Behavior and edge cases.** Tests `x < low` first, then `x > high`. Reversed bounds are
not diagnosed. A NaN `x` passes through because neither comparison succeeds. An in-range
signed zero is returned unchanged. A NaN bound makes the comparison against that bound
false.

**Example**

```helio
import math;

func main() {
    println(clamp_float(1.25, low: 0.0, high: 1.0)); // stdout: 1\n
}
```

## Internal builtins

### `negative_isqrt`

**Signature.** `negative_isqrt() -> void`

**Summary.** Reports an invalid argument to `isqrt`. The checker resolves
this builtin only in the math module source. The emitter lowers it to a
runtime trap with source location, diagnostic text, and exit status 1.

**Behavior and edge cases.** Importing math does not expose this name to
application code. A negative integer reaches the helper when the program
runs, including when the caller passes a negative literal.

**Example**

```helio
import math;

func main() {
    println(isqrt(-1)); // stderr includes: isqrt requires a nonnegative integer
                       // exit status: 1, stdout: empty
}
```

### Compiler bridge

The following names are installed only in the internal bootstrap compilation
mode. They are implemented and used by the compiler, with no public calling
contract. In particular, the parser and checker bridge calls need an active
pass and handles or source offsets from that pass. Zero usually represents
an absent record where indicated. Invalid nonzero handles or mismatched
record kinds trigger internal errors. The position labels below come from
the corresponding C implementations.

Examples are call expressions from the linked compiler source. Read each in
its original scope to see where its arguments come from. The comment gives
the expected return or effect in that context. Most bridge calls have no
stdout effect.

#### Compiler text and parser

| Signature | Behavior and edge cases | Example from compiler source |
| --- | --- | --- |
| `compiler_text_size(text: string) -> int` | Counts bytes in the input string as an int. Length beyond INT64_MAX traps. | `compiler_text_size(names) // Counts bytes in the input string as an int` [source](../compiler/checker.hlo#L43) |
| `compiler_text_byte(text: string, index: int) -> int` | Returns the unsigned byte as an int. Negative and one-past-end indices trap. | `compiler_text_byte(source, pos) // unsigned byte at pos` [source](../compiler/parser.hlo#L62) |
| `compiler_text_slice(text: string, start: int, end: int) -> string` | Returns a borrowed byte interval [start, end). Empty slices are allowed and invalid endpoints trap. The result need not be NUL-terminated. | `compiler_text_slice(source, name.start, name.start + name.width) // Returns a borrowed byte interval [start, end)` [source](../compiler/parser.hlo#L72) |
| `compiler_parse_error(start: int, width: int, message: string) -> void` | Reports the supplied diagnostic at a checked byte offset and width, then exits. | `compiler_parse_error(token.start, token.width, message) // Reports the supplied diagnostic at a checked byte offset and width, then exits` [source](../compiler/parser.hlo#L37) |
| `compiler_parse_get(slot: int) -> int` | Reads parser slot 0–3. The slots hold token kind, token start, token width, and nesting depth. | `compiler_parse_get(0) // token kind` [source](../compiler/parser.hlo#L13) |
| `compiler_parse_set(slot: int, value: int) -> void` | Writes parser slot 0–3. An invalid slot index traps. | `compiler_parse_set(0, token.kind) // stores the current token kind` [source](../compiler/parser.hlo#L7) |
| `compiler_valid_float(start: int, width: int) -> bool` | Tests the source literal with strtod. It rejects non-finite results and underflow to zero reported as ERANGE. Nonzero subnormals are accepted. | `compiler_valid_float(token.start, token.width) // Tests the source literal with strtod` [source](../compiler/parser.hlo#L199) |
| `compiler_node(tag: string, start: int, width: int) -> int` | Creates an AST node with the given tag and source span. An unknown tag traps. | `compiler_node(kind, token.start, token.width) // Creates an AST node with the given tag and source span` [source](../compiler/parser.hlo#L101) |
| `compiler_node_children(id: int, a: int, b: int, c: int) -> void` | Sets the a, b, and c child handles. Zero in a child position clears that link. | `compiler_node_children(result.id, condition.id, yes, no) // Sets the a, b, and c child handles` [source](../compiler/parser.hlo#L125) |
| `compiler_node_link(id: int, next: int) -> void` | Sets the next AST link. Zero ends the list. | `compiler_node_link(list.last, item) // Sets the next AST link` [source](../compiler/parser.hlo#L110) |
| `compiler_node_detail(id: int, op: int, type: int, mutable: bool) -> void` | Stores the operator code, optional type annotation, and mutability flag on a node. | `compiler_node_detail(result.id, kind, 0, false) // Stores the operator code, optional type annotation, and mutability flag on a node` [source](../compiler/parser.hlo#L207) |
| `compiler_node_name(id: int, start: int, width: int) -> void` | Attaches a source span for the binding name, such as the index in a range loop. | `compiler_node_name(result.id, name.start, name.width) // Attaches a source span for the binding name, such as the index in a range loop` [source](../compiler/parser.hlo#L320) |
| `compiler_branch_statement(id: int) -> void` | Retags an `if` or `match` node as a statement. | `compiler_branch_statement(value.id)` [source](../compiler/parser.hlo#L412) |
| `compiler_named_type(start: int, width: int) -> int` | Looks up or interns a type by source name. Forward names may still be undeclared. | `compiler_named_type(token.start, token.width) // Looks up or interns a type by source name` [source](../compiler/parser.hlo#L54) |
| `compiler_array_type(element: int, length: int, start: int, width: int) -> int` | Interns a fixed array from its element type and length. Records the source span if the type lacks one. | `compiler_array_type(element, length, opener.start, opener.width) // Interns a fixed array from its element type and length` [source](../compiler/parser.hlo#L97) |
| `compiler_parse_is_scoped(id: int) -> bool` | Tests whether a parsed type is scoped, including through a tagged payload. | `compiler_parse_is_scoped(element)` [source](../compiler/parser.hlo#L89) |
| `compiler_parse_tagged_type(element: int, failure: int, start: int, width: int) -> int` | Interns a tagged type and records its source span. A zero failure handle selects an option. | `compiler_parse_tagged_type(element, failure, name.start, name.width)` [source](../compiler/parser.hlo#L94) |
| `compiler_parse_buffer_type(owned: bool, element: int) -> int` | Interns an owned or view type for the given element. The flag selects owned when true. | `compiler_parse_buffer_type(text == "owned", element) // Interns an owned or view type for the given element` [source](../compiler/parser.hlo#L95) |
| `compiler_type_is_void(id: int) -> bool` | Returns whether the parser's type handle identifies void. | `compiler_type_is_void(element) // Returns whether the parser's type handle identifies void` [source](../compiler/parser.hlo#L87) |
| `compiler_type_declared(id: int) -> bool` | Returns the type's declared flag. | `compiler_type_declared(type_id) // Returns the type's declared flag` [source](../compiler/parser.hlo#L420) |
| `compiler_declare_type(id: int, start: int, width: int) -> void` | Marks the type declared and attaches the declaration name span. | `compiler_declare_type(type_id, name.start, name.width) // Marks the type declared and attaches the declaration name span` [source](../compiler/parser.hlo#L421) |
| `compiler_type_fields(id: int, first: int) -> void` | Attaches the first field to a type. Zero represents an empty field list. | `compiler_type_fields(type_id, fields) // Attaches the first field to a type` [source](../compiler/parser.hlo#L425) |
| `compiler_has_field(first: int, start: int, width: int) -> bool` | Searches an existing field or parameter list for a name matching the supplied span. Zero as first means an empty list. | `compiler_has_field(list.first, name.start, name.width) // Searches an existing field or parameter list for a name matching the supplied span` [source](../compiler/parser.hlo#L386) |
| `compiler_field(start: int, width: int, type: int) -> int` | Allocates a typed field or parameter with the supplied name span. | `compiler_field(name.start, name.width, field_type) // Allocates a typed field or parameter with the supplied name span` [source](../compiler/parser.hlo#L395) |
| `compiler_field_link(id: int, next: int) -> void` | Sets the next field or parameter link. Zero terminates the list. | `compiler_field_link(list.last, item) // Sets the next field or parameter link` [source](../compiler/parser.hlo#L109) |
| `compiler_field_default(id: int, value: int) -> void` | Attaches a default expression node to a parameter. Zero clears it. | `compiler_field_default(field, parse_expression(source, 1).id) // Attaches a default expression node to a parameter` [source](../compiler/parser.hlo#L397) |
| `compiler_require_new_function(start: int, width: int) -> void` | Checks for a function name collision and reports a diagnostic if one exists. | `compiler_require_new_function(name.start, name.width) // Checks for a function name collision and reports a diagnostic if one exists` [source](../compiler/parser.hlo#L428) |
| `compiler_import(start: int, width: int) -> void` | Records a supported math import. An unknown or duplicate module raises a diagnostic. | `compiler_import(module.start, module.width) // Records a supported math import` [source](../compiler/parser.hlo#L414) |
| `compiler_function(start: int, width: int, params: int, result: int, body: int) -> void` | Appends a function to the program. Zero result selects void, and zero params means no parameters. | `compiler_function(name.start, name.width, params, result, body) // Appends a function to the program` [source](../compiler/parser.hlo#L433) |

#### Compiler checker

| Signature | Behavior and edge cases | Example from compiler source |
| --- | --- | --- |
| `compiler_check_kind(handle: int) -> string` | Returns the AST node's kind label. | `compiler_check_kind(node) // Returns the AST node's kind label` [source](../compiler/checker.hlo#L82) |
| `compiler_check_child(handle: int, index: int) -> int` | Returns child a, b, c, or next at index 0–3. An absent child returns zero. An invalid index traps. | `compiler_check_child(node, 0) // Returns child a, b, c, or next at index 0–3` [source](../compiler/checker.hlo#L97) |
| `compiler_check_text(handle: int) -> string` | Borrows the source bytes covered by the AST node span. | `compiler_check_text(node) // Borrows the source bytes covered by the AST node span` [source](../compiler/checker.hlo#L133) |
| `compiler_check_op(handle: int) -> string` | Returns the source spelling associated with the node's operator token. | `compiler_check_op(node) // Returns the source spelling associated with the node's operator token` [source](../compiler/checker.hlo#L285) |
| `compiler_check_error(handle: int, message: string) -> void` | Reports a diagnostic at the given node span and exits. | `compiler_check_error(node, reason) // Reports a diagnostic at the given node span and exits` [source](../compiler/checker.hlo#L75) |
| `compiler_check_depth(enter: bool) -> int` | Increments the expression nesting counter when enter is true and decrements it otherwise. Returns the updated depth. | `compiler_check_depth(true) // increments and returns depth` [source](../compiler/checker.hlo#L382) |
| `compiler_check_primitive(kind: int) -> int` | Returns a type handle for kind 0–4, corresponding to void, int, float, bool, and string. Other indices trap. | `compiler_check_primitive(0) // void type handle` [source](../compiler/checker.hlo#L294) |
| `compiler_check_type(handle: int, annotation: bool) -> int` | Returns the parsed annotation when annotation is true and the checked type otherwise. An absent type returns zero. | `compiler_check_type(node, true) // annotation handle or 0` [source](../compiler/checker.hlo#L232) |
| `compiler_check_set_type(handle: int, type: int) -> void` | Stores the computed type on a node. | `compiler_check_set_type(node, result) // Stores the computed type on a node` [source](../compiler/checker.hlo#L329) |
| `compiler_check_type_kind(handle: int) -> int` | Returns the internal kind number for a checked type handle. | `compiler_check_type_kind(left) // Returns the internal kind number for a checked type handle` [source](../compiler/checker.hlo#L74) |
| `compiler_check_type_name(handle: int) -> string` | Formats a type name, including array lengths and buffer element types. | `compiler_check_type_name(expected) // Formats a type name, including array lengths and buffer element types` [source](../compiler/checker.hlo#L67) |
| `compiler_check_element(handle: int) -> int` | Returns the array or buffer element, option payload, or result success type handle. No element yields zero. | `compiler_check_element(type)` [source](../compiler/checker.hlo#L306) |
| `compiler_check_failure(handle: int) -> int` | Returns a result's error type handle, or zero for a type without one. | `compiler_check_failure(type)` [source](../compiler/checker.hlo#L310) |
| `compiler_check_is_scoped(handle: int) -> bool` | Tests whether the type is scoped, including through tagged payloads. | `compiler_check_is_scoped(target)` [source](../compiler/checker.hlo#L288) |
| `compiler_check_is_move_only(handle: int) -> bool` | Tests whether moving the type consumes the source binding. | `compiler_check_is_move_only(type)` [source](../compiler/checker.hlo#L82) |
| `compiler_check_array(handle: int, element: int, length: int) -> int` | Interns an array type and saves the node span when the interned type lacks a source name. | `compiler_check_array(node, element, length) // Interns an array type and saves the node span when the interned type lacks a source name` [source](../compiler/checker.hlo#L219) |
| `compiler_check_math_constant(handle: int) -> bool` | Tests whether the node's text names PI or E with math imported. | `compiler_check_math_constant(node) // Tests whether the node's text names PI or E with math imported` [source](../compiler/checker.hlo#L342) |
| `compiler_check_binding(handle: int) -> int` | Resolves a node's name in the active lexical scope and updates its symbol pointer. Returns its type handle or zero for a missing name. | `compiler_check_binding(node) // Resolves a node's name in the active lexical scope and updates its symbol pointer` [source](../compiler/checker.hlo#L264) |
| `compiler_check_mutable(handle: int) -> bool` | Returns whether the node is associated with a mutable symbol. No associated symbol yields false. | `compiler_check_mutable(root) // Returns whether the node is associated with a mutable symbol` [source](../compiler/checker.hlo#L282) |
| `compiler_check_target(handle: int) -> int` | Resolves the call's function and updates the AST. Missing or inaccessible functions yield zero. | `compiler_check_target(node) // Resolves the call's function and updates the AST` [source](../compiler/checker.hlo#L131) |
| `compiler_check_params(handle: int) -> int` | Returns a function's first parameter handle, or zero for an empty list. | `compiler_check_params(target) // Returns a function's first parameter handle, or zero for an empty list` [source](../compiler/checker.hlo#L137) |
| `compiler_check_result(handle: int) -> int` | Returns the function's result type handle. | `compiler_check_result(target) // Returns the function's result type handle` [source](../compiler/checker.hlo#L187) |
| `compiler_check_native(handle: int) -> bool` | Tests whether the function has a native implementation name. | `compiler_check_native(target) // true for a native target` [source](../compiler/checker.hlo#L163) |
| `compiler_check_fields(handle: int) -> int` | Returns a type's first struct field handle, or zero for an empty list. | `compiler_check_fields(type) // Returns a type's first struct field handle, or zero for an empty list` [source](../compiler/checker.hlo#L223) |
| `compiler_check_field_next(handle: int) -> int` | Returns the next field or parameter handle, or zero at the end. | `compiler_check_field_next(parameter) // Returns the next field or parameter handle, or zero at the end` [source](../compiler/checker.hlo#L149) |
| `compiler_check_field_type(handle: int) -> int` | Returns a field or parameter's declared type handle. | `compiler_check_field_type(parameter) // Returns a field or parameter's declared type handle` [source](../compiler/checker.hlo#L162) |
| `compiler_check_field_name(handle: int) -> string` | Borrows a field or parameter name. The result is empty for an unnamed native parameter. | `compiler_check_field_name(parameter) // Borrows a field or parameter name` [source](../compiler/checker.hlo#L148) |
| `compiler_check_default(handle: int) -> int` | Returns a parameter's default expression handle, or zero if absent. | `compiler_check_default(parameter) // Returns a parameter's default expression handle, or zero if absent` [source](../compiler/checker.hlo#L177) |
| `compiler_check_argument(call: int, parameter: int) -> int` | Returns an already bound expression for a call and parameter, or zero if unbound. | `compiler_check_argument(node, parameter) // Returns an already bound expression for a call and parameter, or zero if unbound` [source](../compiler/checker.hlo#L152) |
| `compiler_check_bind_argument(call: int, parameter: int, argument: int) -> void` | Binds an explicit argument to a parameter slot. Zero selects the default. A named argument node contributes its child expression. | `compiler_check_bind_argument(node, parameter, 0) // fills the slot with its default` [source](../compiler/checker.hlo#L183) |
| `compiler_check_scope() -> int` | Returns a handle for the current symbol-list head, or zero for an empty scope. | `compiler_check_scope() // scope boundary handle` [source](../compiler/checker.hlo#L571) |
| `compiler_check_restore_scope(scope: int) -> void` | Resets the current symbol-list head to a previously saved scope. Zero clears the scope. | `compiler_check_restore_scope(scope) // Resets the current symbol-list head to a previously saved scope` [source](../compiler/checker.hlo#L442) |
| `compiler_check_bind_span(handle: int) -> int` | Returns the span handle for a binding name. Range indices and pattern bindings use a separate name span. A pattern without a payload binding yields zero. | `compiler_check_bind_span(arm)` [source](../compiler/checker.hlo#L344) |
| `compiler_check_param_span(handle: int) -> int` | Returns the parameter's name span handle. | `compiler_check_param_span(parameter) // Returns the parameter's name span handle` [source](../compiler/checker.hlo#L575) |
| `compiler_check_function_span(handle: int) -> int` | Returns the function's name span handle. | `compiler_check_function_span(function) // Returns the function's name span handle` [source](../compiler/checker.hlo#L518) |
| `compiler_check_span_error(handle: int, message: string) -> void` | Reports a diagnostic at the given span handle and exits. | `compiler_check_span_error(span, "duplicate binding") // Reports a diagnostic at the given span handle and exits` [source](../compiler/checker.hlo#L390) |
| `compiler_check_duplicate(handle: int, boundary: int) -> bool` | Searches active bindings up to the supplied scope boundary, exclusive, for a duplicate name. | `compiler_check_duplicate(span, boundary) // Searches active bindings up to the supplied scope boundary, exclusive, for a duplicate name` [source](../compiler/checker.hlo#L390) |
| `compiler_check_declare(handle: int, type: int, mutable: bool, owner: int) -> void` | Adds a symbol to the active scope with its name, type, and mutability. With a nonzero owner, also associates the node with the symbol. | `compiler_check_declare(span, type, mutable, owner) // Adds a symbol to the active scope with its name, type, and mutability` [source](../compiler/checker.hlo#L392) |
| `compiler_check_is_var(handle: int) -> bool` | Reads the binding node's mutable flag from the AST. | `compiler_check_is_var(node) // Reads the binding node's mutable flag from the AST` [source](../compiler/checker.hlo#L489) |
| `compiler_check_discard_branch(handle: int) -> void` | Retags an `if` or `match` as a statement when its result is discarded. | `compiler_check_discard_branch(node)` [source](../compiler/checker.hlo#L487) |
| `compiler_check_body(handle: int) -> int` | Returns the function's body node handle. | `compiler_check_body(function) // Returns the function's body node handle` [source](../compiler/checker.hlo#L581) |
| `compiler_check_save_params(handle: int) -> void` | Saves the current symbol-list head on a function for codegen's parameter lookup. | `compiler_check_save_params(function) // Saves the current symbol-list head on a function for codegen's parameter lookup` [source](../compiler/checker.hlo#L579) |
| `compiler_check_stops(handle: int) -> bool` | Reads the node's recorded control-transfer flag. | `compiler_check_stops(yes) // Reads the node's recorded control-transfer flag` [source](../compiler/checker.hlo#L307) |
| `compiler_check_set_stops(handle: int, stops: bool) -> void` | Stores the node's control-transfer flag. | `compiler_check_set_stops(node, yes_stops && no_stops) // Stores the node's control-transfer flag` [source](../compiler/checker.hlo#L320) |
| `compiler_check_scoped_type(kind: int, element: int) -> int` | Interns a scoped type for the requested kind and element. Arena has no element, represented by zero. | `compiler_check_scoped_type(8, last) // owned type handle` [source](../compiler/checker.hlo#L123) |
| `compiler_check_origin(handle: int) -> int` | Returns the AST value's recorded arena-origin depth. | `compiler_check_origin(node) // Returns the AST value's recorded arena-origin depth` [source](../compiler/checker.hlo#L91) |
| `compiler_check_set_origin(handle: int, depth: int) -> void` | Stores the value's arena-origin depth. | `compiler_check_set_origin(node, compiler_check_origin(first)) // Stores the value's arena-origin depth` [source](../compiler/checker.hlo#L119) |
| `compiler_check_binding_depth(handle: int, origin: bool) -> int` | Returns the resolved symbol's origin depth if origin is true or its declaration depth otherwise. | `compiler_check_binding_depth(node, false) // Returns the resolved symbol's origin depth if origin is true or its declaration depth otherwise` [source](../compiler/checker.hlo#L83) |
| `compiler_check_lifetime(depth: int, origin: int) -> void` | Sets declaration and origin depth on the most recently added symbol. | `compiler_check_lifetime(inner.scope_depth, inner.scope_depth) // Sets declaration and origin depth on the most recently added symbol` [source](../compiler/checker.hlo#L476) |
| `compiler_check_moved(handle: int) -> bool` | Reads the resolved symbol's moved flag. | `compiler_check_moved(root) // Reads the resolved symbol's moved flag` [source](../compiler/checker.hlo#L293) |
| `compiler_check_mark_moved(handle: int) -> void` | Sets the resolved symbol's moved flag. | `compiler_check_mark_moved(node) // Sets the resolved symbol's moved flag` [source](../compiler/checker.hlo#L86) |
| `compiler_check_move_snapshot() -> string` | Returns one binary byte per visible move-only binding, innermost first. An empty set gives an empty string. | `compiler_check_move_snapshot() // Returns one binary byte per visible move-only binding, innermost first` [source](../compiler/checker.hlo#L386) |
| `compiler_check_restore_moves(bits: string, merge: bool) -> void` | Restores move flags from a snapshot of the same visible move-only bindings. With merge true, combines existing and saved flags with logical OR. | `compiler_check_restore_moves(before, false) // Restores move flags from a snapshot of the same visible move-only bindings` [source](../compiler/checker.hlo#L401) |

#### Compiler driver and emission support

| Signature | Behavior and edge cases | Example from compiler source |
| --- | --- | --- |
| `compiler_int_text(value: int) -> string` | Formats a signed decimal integer as a compiler-owned string. | `compiler_int_text(id) // Formats a signed decimal integer as a compiler-owned string` [source](../compiler/codegen_c.hlo#L36) |
| `compiler_emit(path: string, internal: bool) -> string` | Reads, parses, checks, and emits C for a source file. The internal flag controls bootstrap builtin visibility. Source and compilation errors terminate with a diagnostic. | `compiler_emit(path, internal) // Reads, parses, checks, and emits C for a source file` [source](../compiler/driver.hlo#L16) |
| `compiler_native(source: string, path: string, output: string, run: bool, internal: bool) -> int` | Compiles generated C using CC or cc. It runs the executable or publishes it at output. Returns the build or child status, and diagnoses native build or publication failure. | `compiler_native(compiler_emit(path, internal), path, arg_at(3), false, internal) // Compiles generated C using CC or cc` [source](../compiler/driver.hlo#L16) |
| `compiler_bootstrap() -> int` | Runs the checkout's bootstrap script through sh and returns its process status. | `compiler_bootstrap() // bootstrap script status` [source](../compiler/driver.hlo#L11) |
| `compiler_usage() -> int` | Writes compiler usage to stderr and returns 2. | `compiler_usage() // Writes compiler usage to stderr and returns 2` [source](../compiler/driver.hlo#L4) |
| `compiler_version() -> string` | Returns the string helio followed by a space and the version from stage0/version.h, without a newline. | `compiler_version() // version string` [source](../compiler/driver.hlo#L8) |

The compiler also emits C runtime helper calls for language constructs such
as checked arithmetic, indexing, interpolation, arena teardown, and string
operations. Those `h_*` symbols have no corresponding Helio builtin
registration. For example, surface code interpolates a string literal
instead of calling `h_interpolate`, and uses `.len` without a function call.
