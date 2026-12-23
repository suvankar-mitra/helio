# `struct`

Declares a named value type with named fields.

```text
struct Name "{" Field {("," | ";") Field} [("," | ";")] "}"
Field = name ":" Type
```

Fields are non-empty, unique, non-`void`, and non-scoped. Structs cannot be
recursive. A literal supplies every field exactly once by name. Assignment,
argument passing, and return copy a struct; field mutation requires a `var`
root.

```helio
struct Point { x: int, y: int }
func main() { val point = Point { x: 2, y: 3 }; println(point.x); }
```

See [structs](../types/structs.md).
