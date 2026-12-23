# Fixed-size arrays

An array type is `[T; N]`; an array literal such as `[1, 2]` infers its type.
Arrays have a static size, `.len`, and checked zero-based indexing. Assignment,
calls, and returns copy arrays. They have no equality operators. Replacing an
element requires a `var` root.

```helio
func main() { var values = [3, 4]; values[1] = 9; println(values.len); }
```
