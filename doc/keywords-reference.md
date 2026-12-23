# Helio keyword reference

Helio has **15 reserved words**. The
[Helio lexer](../compiler/lexer.hlo) and [Stage 0 lexer](../stage0/seed_parser.c)
classify the same spellings. The parser also recognizes
[contextual forms](#contextual-forms) that the lexer classifies as identifiers.

The lexer treats `//` line comments and `/* ... */` block comments as
whitespace between tokens. A block comment can span lines and ends at the
first `*/`. An unterminated block comment is diagnosed at its opening
`/*`. Inside string text, comment delimiters are ordinary characters.

The syntax boxes use `name` for an identifier, `Expr` for an expression,
`Type` for a type, and `Block` for a brace-delimited block. Quoted punctuation
is literal, brackets mark optional syntax, and braces mark repetition. Each
Helio example is a complete program. The [example index](examples/README.md)
links to runnable source files grouped by concept. See the
[builtin reference](builtins-reference.md) for callable names.

## Reserved words

[`val`](#val) · [`var`](#var) · [`func`](#func) · [`struct`](#struct) · [`if`](#if) · [`else`](#else) · [`for`](#for) · [`in`](#in) · [`break`](#break) · [`continue`](#continue) · [`return`](#return) · [`true`](#true) · [`false`](#false) · [`arena`](#arena) · [`match`](#match)

### `val`

**Syntax**

```text
val name [":" Type] "=" Expr ";"
```

**Summary.** Declares an immutable local binding.

**Rules and constraints.** An initializer is required. With no annotation, its type is
inferred. With an annotation, the types must match. A binding cannot have type `void`,
and a lexical arena name cannot be its initializer.

**Minimal example**

```helio
func main() {
    val answer: int = 42;
    println(answer);
}
```

**Edge cases and notes.** The name is visible after the initializer. A nested block may
shadow it, but the same scope cannot declare it twice. Assignment through a `val`,
including into its struct fields or array elements, is rejected. Initializing from an
owned handle moves the source.

### `var`

**Syntax**

```text
var name [":" Type] "=" Expr ";"
```

**Summary.** Declares a mutable local binding.

**Rules and constraints.** Initialization, type matching, and scope follow the same
rules as `val`. Assignment requires the binding's existing type. Writable fields and
elements must be rooted in a `var` binding.

**Minimal example**

```helio
func main() {
    var count = 1;
    count += 2;
    println(count);
}
```

**Edge cases and notes.** A `var` view may be rebound within lifetime limits, but its
elements are read-only. Rebinding an owned handle moves the source. A moved binding
cannot be reused.

### `func`

**Syntax**

```text
func name "(" [Param {"," Param} [","]] ")" ["->" Type ["in" name]] Block
Param = name ":" Type ["=" Expr]
```

**Summary.** Declares a top-level function with typed parameters and an optional result type.

**Rules and constraints.** Parameter names are unique and immutable. Parameters cannot
have type `void`. The default result is `void`. A non-void function must explicitly
return or supply a correctly typed final expression ending in `;` on each path
that reaches the end.
Arena capabilities may be parameters when a function needs to allocate. Scoped
parameters remain ordinary `owned[T]` or `view[T]` handles. A scoped **result** has
an explicit provenance contract, for example `-> owned[int] in memory`, where
`memory` is an `arena` parameter. The contract is checked at each call and does not
transfer or destroy the arena.

**Minimal example**

```helio
func add(a: int, b: int = 1) -> int {
    a + b;
}

func main() {
    println(add(4, b: 2));
}
```

**Edge cases and notes.** Calls may be recursive or refer to later declarations.
Function names cannot duplicate other functions or available public builtins. Positional
arguments precede named ones. Explicit arguments evaluate in source order, then omitted
defaults in parameter order. Defaults are type-checked at declaration and must be
constant expressions. They cannot call a function or capture a binding. `main` takes no
parameters and returns `int` or `void`.

### `struct`

**Syntax**

```text
struct name "{" Field {Sep Field} [Sep] "}"
Field = name ":" Type
Sep = "," | ";"
Literal = name "{" name ":" Expr {"," name ":" Expr} [","] "}"
```

**Summary.** Declares a top-level value type with named fields. Construct values with a
type name and field initializers.

**Rules and constraints.** At least one field is required. Field names are unique.
Fields cannot be `void` or scoped types. Value types cannot be recursive, including
through fixed arrays. A literal must initialize each declared field exactly once with
its declared type.

**Minimal example**

```helio
struct Point { x: int; y: int }

func main() {
    var p = Point { y: 3, x: 2 };
    p.x += 1;
    println(p.x);
}
```

**Edge cases and notes.** Field separators in declarations can be commas or semicolons.
Initializers in literals use commas. Assignment, parameter passing, and returning a
struct copy the value. Field mutation requires a writable root, and structs have no
equality operators.

### `if`

**Syntax**

```text
if Expr Block [else (Block | If)]
If = if Expr Block [else (Block | If)]
```

**Summary.** Evaluates a boolean condition and selects a branch. It can also produce a value.

**Rules and constraints.** The condition must have type `bool`. A value-producing `if`
requires an `else` and matching result types on branches that reach the join. Each
branch block has its own lexical scope.

**Minimal example**

```helio
func main() {
    val n = 3;
    if n > 0 { println("positive"); }
    val result = if n == 3 { 1; } else { 0; };
    println(result);
}
```

**Edge cases and notes.** A standalone `if` statement ends at its closing brace
and may omit `else`. To supply the enclosing block's value with a final `if`
expression, end that expression with `;` after its closing brace. The final
expression inside each value-producing branch also ends with `;`. A branch
that transfers control does not need to produce the join value.

### `else`

**Syntax**

```text
else Block
else if Expr Block [else (Block | If)]
```

**Summary.** Adds the false branch to an `if`. `else if` tests another condition only if
the earlier condition was false.

**Rules and constraints.** An `else` must immediately follow the preceding `if` branch
block. It accepts a block or another `if`. A chain used as a value must supply an
alternative for all conditions being false.

**Minimal example**

```helio
func main() {
    val n = 0;
    println(if n > 0 { "positive"; } else if n < 0 { "negative"; } else { "zero"; });
}
```

**Edge cases and notes.** An `else if` is a nested conditional on the false path. An
arbitrary expression after `else` needs a block around it.

### `for`

**Syntax**

```text
for Expr Block
for name in Expr ".." Expr Block
```

**Summary.** Repeats a block while a condition holds, or iterates through an integer range.

**Rules and constraints.** The condition form requires `bool` and reevaluates it before
each iteration. The range form requires two `int` bounds and declares an immutable `int`
index in the body. Both forms require a block.

**Minimal example**

```helio
func main() {
    var left = 2;
    for left > 0 { left -= 1; }
    for i in 0..2 { println(i); }
}
```

**Edge cases and notes.** Use `for true` for an unconditional loop. The checker rejects
moving an owned handle declared outside a repeating body or condition. Loops do not
establish that a non-void function returns on every path.

### `in`

**Syntax**

```text
for name in Expr ".." Expr Block
```

**Summary.** Separates a range loop's index name from its bounds.

**Rules and constraints.** It occurs only in the range form of `for`. The lower bound is
inclusive and the upper bound exclusive. The index is immutable and belongs to the body
scope.

**Minimal example**

```helio
func main() {
    for i in 2..4 { println(i); }
}
```

**Edge cases and notes.** Both bounds evaluate once per loop entry, from left to right,
in the enclosing scope before the index is bound. An upper bound at or below the lower
bound gives no iterations. `in` has no membership test or collection iteration form.

### `break`

**Syntax**

```text
break ";"
```

**Summary.** Exits the nearest enclosing loop.

**Rules and constraints.** It is valid only in loop context, requires a semicolon, and
takes no label or value.

**Minimal example**

```helio
func main() {
    for i in 0..3 {
        if i == 1 { break; }
        println(i);
    }
}
```

**Edge cases and notes.** An arena is torn down if the transfer leaves its block. An
arena surrounding the whole loop remains active.

### `continue`

**Syntax**

```text
continue ";"
```

**Summary.** Skips the rest of the current iteration of the nearest enclosing loop.

**Rules and constraints.** It is valid only in loop context, requires a semicolon, and
takes no label or value.

**Minimal example**

```helio
func main() {
    for i in 0..3 {
        if i == 1 { continue; }
        println(i);
    }
}
```

**Edge cases and notes.** A range loop advances its index before the next iteration. A
conditional loop reevaluates its condition. Arenas whose blocks are exited are torn
down.

### `return`

**Syntax**

```text
return [Expr] ";"
```

**Summary.** Leaves the current function with an optional result.

**Rules and constraints.** Both `return;` and `return Expr;` require a
semicolon, including immediately before `}`. An expression after `return`
must match the function result type. Bare `return;` is valid in void functions.
Arena-backed handles and views cannot escape through a return.

**Minimal example**

```helio
func pick(flag: bool) -> int {
    if flag { return 1; }
    return 2;
}

func main() {
    println(pick(false));
}
```

**Edge cases and notes.** A non-void function can return a final expression
implicitly, as in `func two() -> int { 2; }`. A `return` can appear inside
nested blocks. Its value is evaluated before arenas are torn down.

### `true`

**Syntax**

```text
true
```

**Summary.** The boolean literal for truth.

**Rules and constraints.** Its type is `bool`. It works in boolean expressions,
comparisons with booleans, and boolean conditions. It is not an integer.

**Minimal example**

```helio
func main() {
    val ok: bool = true;
    println(ok);
}
```

**Edge cases and notes.** Spelling is lowercase and case-sensitive. Printing it writes `true`.

### `false`

**Syntax**

```text
false
```

**Summary.** The boolean literal for falsity.

**Rules and constraints.** Its type is `bool`. It works in boolean expressions,
comparisons with booleans, and boolean conditions. It is not an integer.

**Minimal example**

```helio
func main() {
    val ready: bool = false;
    println(!ready);
}
```

**Edge cases and notes.** Spelling is lowercase and case-sensitive. Printing the literal
writes `false`.

### `arena`

**Syntax**

```text
arena name Block
```

**Summary.** Creates a lexical allocation arena whose buffers are freed together at scope exit.

**Rules and constraints.** The arena name is immutable and usable as the first
argument to `alloc`, `buffer_new`, or `buffer_with_capacity`. The name belongs to the arena block's scope. The checker rejects
scoped values that would escape through an outer binding or a return.

**Minimal example**

```helio
func main() {
    arena scratch {
        val buffer = alloc(scratch, 1, 7);
        println(buffer[0]);
    }
}
```

**Edge cases and notes.** Moving an owned handle does not destroy its backing storage.
Arena teardown happens on normal fallthrough and on `return`, `break`, or `continue`
that crosses its boundary. See [`alloc` and `slice`](builtins-reference.md#alloc).

### `match`

**Syntax**

```text
match Expr "{" Case Case "}"
Case = "some" "(" name ")" Block | "none" Block
     | "ok" "(" name ")" Block | "err" "(" name ")" Block
```

**Summary.** Evaluates an option or result once and executes its active arm. An
arm's payload binding is immutable and local to that arm.

**Rules and constraints.** An option requires one `some` and one `none` arm. A
result requires one `ok` and one `err` arm. The arms may appear in either order.
When `match` produces a value, arms that reach the join must produce the same
type. End each arm's final expression with `;`. A final `match` expression
that supplies the enclosing block's value also ends with `;` after its
closing brace. A standalone `match` statement ends at its closing brace.
Arms can use the same control transfers as other blocks.

**Minimal example**

```helio
func main() {
    val reading = tag option[int].some(42);
    val text = match reading {
        some(value) { "reading: $value"; }
        none { "no reading"; }
    };
    println(text);
}
```

**Edge cases and notes.** Matching a value whose type can contain an owned
handle consumes it before either arm executes, even if the active case has no
owned payload. A match binding inherits the backing arena's lifetime when its
payload is scoped. The [recoverable error examples](examples/README.md#recoverable-errors)
show an optional lookup, a result returned from a function, and nested tags
with a scoped payload.

## Contextual forms

The lexer emits an identifier for these spellings. The parser interprets
`import` before the first declaration and `owned`, `view`, `option`, or
`result` followed by `[` in a type position. In an expression, `tag` followed
by a type name introduces a tagged value. Other uses follow identifier rules.

### `import`

**Syntax**

```text
import module ";"
import "./relative/file.hlo" ";"
```

**Summary.** Loads `math`, or a file-relative source module, before top-level declarations.

**Rules and constraints.** The parser recognizes `import` at the start of the source
file. `import math;` remains the sole unqualified standard import. Local paths
must begin with `./` or `../`, end in `.hlo`, and are resolved relative to the
importing file. Their basename (without `.hlo`) is the namespace; it must be a
valid Helio identifier. Imports are recursive, parsed/type-checked once, and
may not form cycles. A file may not import the same module twice, and two
reachable files may not have the same basename. The semicolon is required.

Local declarations are private by default. Only `pub func` and `pub struct`
are visible outside their file, and must be selected as `module.member`.
Imported declarations are never injected into the importing file's unqualified
scope. Only the root file may define `main`. The compiler emits one C99 unit
and prefixes imported function symbols with the module basename; there is no
runtime loader or module initialization protocol.

**Minimal example**

```helio
import math;

func main() {
    println(isqrt(9));
}
```

**Edge cases and notes.** The functions and constants are unqualified. A function
declaration colliding with an imported function is rejected. Local bindings can shadow
`PI` and `E`.

### `pub`

**Syntax**

```text
pub func name(...) { ... }
pub struct Name { ... }
```

**Summary.** Marks a function or value struct as part of a local source
module's explicit API. `pub` is meaningful only on top-level `func` and
`struct` declarations; unmarked declarations stay private.

### `owned`

**Syntax**

```text
owned "[" Type "]"
```

**Summary.** Names a move-only handle to an arena-allocated buffer.

**Rules and constraints.** The element type must be a non-void value type. Scoped types
cannot appear as elements or struct fields or be returned. Binding from, assigning from,
or passing an owned handle consumes the source.

**Minimal example**

```helio
func main() {
    arena scratch {
        val source: owned[int] = alloc(scratch, 1, 7);
        val moved = source;
        println(moved[0]);
    }
}
```

**Edge cases and notes.** A handle must be live along every path that reaches a read.
Both indexing and `.len` are reads. A mutable handle permits checked element writes.
`slice` uses the handle without moving it.

### `view`

**Syntax**

```text
view "[" Type "]"
```

**Summary.** Names a copyable, read-only view of arena-backed elements.

**Rules and constraints.** The element type must be a non-void value type. Views can be
parameters, but they cannot be returned or stored in arrays or structs. A view cannot
escape the lifetime tracked for its backing storage.

**Minimal example**

```helio
func main() {
    arena scratch {
        val data = alloc(scratch, 3, 7);
        val part: view[int] = slice(data, 1, 3);
        println(part.len);
    }
}
```

**Edge cases and notes.** Views alias existing data. They see writes to the backing
buffer and remain valid after a move of its handle, until its arena ends. Indices are
bounds-checked.

### `option`, `result`, and `tag`

**Syntax**

```text
option "[" Type "]"
result "[" Type "," Type "]"
tag option "[" Type "]" "." ("some" "(" Expr ")" | "none" "(" ")")
tag result "[" Type "," Type "]" "." ("ok" | "err") "(" Expr ")"
```

**Summary.** `option[T]` represents a value of type `T` or its absence.
`result[T, E]` represents success with a value of type `T` or failure with an
error of type `E`. Use `tag` to construct a variant and [`match`](#match) to
read its payload.

**Rules and constraints.** Payload types are explicit and cannot be `void`.
Constructing a variant checks its payload type and moves any owned value into
the container. Tags containing scoped types, including through nested tags,
follow the same lifetime restrictions as their payloads. They may be local
bindings or parameters. They cannot be function results, struct fields, or
array or buffer elements.

**Minimal example**

```helio
func main() {
    val answer = tag result[int, string].err("input was empty");
    match answer {
        ok(value) { println(value); }
        err(message) { println(message); }
    }
}
```

**Edge cases and notes.** A plain tag is a copyable value. A tag type containing
an owned handle is move-only regardless of its active variant. Use
`option[T]` when the caller only needs to know whether a value exists, and
`result[T, E]` when the caller needs to know why the operation failed.

### Fallible propagation: `?`

**Syntax**

```text
Expr "?" ["else" "return" Expr]
```

**Summary.** Postfix `?` unwraps the `some` or `ok` payload of an `option[T]`
or `result[T, E]`. On `none` or `err`, it returns immediately from the current
function. Without a fallback, an `option` function must return an `option`, and
a `result` function must return a `result` with the same error type; the
success payload types may differ. `? else return value` instead returns the
explicit value, which must match the current function's result type.

```helio
func next(text: string) -> option[int] {
    val value = parse_int(text)?;
    tag option[int].some(value + 1);
}

func count_or_zero(text: string) -> int {
    val value = parse_int(text)? else return 0;
    value;
}
```

**Rules and constraints.** The operand is evaluated once. Extracting a tag
with an owned payload moves the tag. Arena teardown follows the same normal
return path as `return`; no stack-unwinding exceptions are involved.

### Other special identifiers

| Spelling | Meaning |
| --- | --- |
| `int`, `float`, `bool`, `string`, `void` | Predeclared type names. They are lexer identifiers. `int` is signed 64-bit, `float` is C `double`, and `string` is a byte string. `void` denotes absence of a value and cannot be used for a binding, parameter, field, or element. |
| `main` | Required entry function. It takes no parameters. A void entry exits with status zero, and an integer result is reduced modulo 256. |
| `math` | The module identifier accepted after contextual `import`. |
| `len` | Read-only byte-count `int` member on strings and read-only element-count member on fixed arrays, owned buffers, and views. It can also be an ordinary declared field name on a struct. |
| `PI`, `E` | Float constants available after `import math;`. |

Grammar and checking are implemented in [the parser](../compiler/parser.hlo),
[the checker](../compiler/checker.hlo), and their
[Stage 0 counterparts](../stage0/).
