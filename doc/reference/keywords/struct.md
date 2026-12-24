# `struct`

Declares a named value type with named fields.

```text
struct Name "{" Field {("," | ";") Field} [("," | ";")] "}"
Field = name ":" Type ["in" owner_field]
```

Fields have unique names and non-`void` types. A literal supplies every field
exactly once. Recursive layouts are invalid. Ordinary structs copy by value
and require a `var` root for field mutation. A struct with an `arena_owner`
field [moves as a unit](../types/structs.md#move-only-owner-structs) and
can contain handles associated with that owner.

```helio
struct Point { x: int, y: int }
func main() { val point = Point { x: 2, y: 3 }; println(point.x); }
```

See [structs](../types/structs.md).
