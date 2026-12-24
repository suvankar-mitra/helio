# Types

Helio is statically typed. Types must match exactly unless a documented
operation defines another rule; there are no implicit coercions.

| Family | Types | Reference |
| --- | --- | --- |
| Primitives | `int`, `float`, `bool`, `string`, `void` | [Primitive values](primitive-values.md) |
| Fixed-size sequence | `[T; N]`, plus parameter-only `[T]` specialization | [Arrays](arrays.md) |
| Named aggregates | Value structs and move-only owner structs | [Structs](structs.md) |
| Tagged outcomes | `option[T]`, `result[T, E]` | [Options and results](tagged-types.md) |
| Transferable ownership | `arena_owner` | [Arena owners](arena-owner.md) |
| Arena-backed storage | `owned[T]`, `view[T]`, `owned[buffer]`, `arena` (capability parameter) | [Scoped handles](scoped-handles.md) |

See [bindings and mutability](../concepts/bindings-and-mutability.md) for
type inference and annotations, and the [Helio Book](../../cookbook/README.md)
for guided lessons.
