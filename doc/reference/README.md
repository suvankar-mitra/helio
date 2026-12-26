# Helio language reference

This is the canonical reference for Helio. Each public keyword, contextual
form, builtin, type, language concept, and command has a stable page. These
pages define syntax and behaviour; the [Helio Book](../cookbook/README.md)
teaches the same features in a beginner-friendly order, and
[examples](../examples/README.md) provide complete programs to run.

## Start here

- [Program structure and `main`](concepts/programs-and-main.md)
- [Values and types](types/README.md)
- Convert text to [integers](builtins/parse-int.md) or [floats](builtins/parse-float.md) and [handle missing values](keywords/match.md)
- [Expressions and operators](concepts/expressions-and-operators.md)
- [Tuple assignment](concepts/tuple-assignment.md)
- [Functions and calls](concepts/functions-and-calls.md)
- [Automatic text storage](concepts/string-interpolation.md#automatic-text-storage) and [explicit arenas](concepts/arenas-and-lifetimes.md)
- [Automatic collections](types/scoped-handles.md#automatic-local-storage) and [fresh owned results](concepts/arenas-and-lifetimes.md#returning-fresh-owned-collections)
- [CLI commands](cli/README.md)

## Language

- [Keywords](keywords/README.md)
- [Types](types/README.md)
- [Concepts](concepts/README.md)
- [Builtins](builtins/README.md)

## Reference-page contract

Each page answers the same questions: what the feature is for, its accepted
syntax or signature, rules enforced before native compilation, runtime
behaviour where relevant, and a runnable example or the nearest complete
example. A page may link outward for a worked lesson, but it does not defer
its own semantic contract to another document.

The old [keyword](../keywords-reference.md) and
[builtin](../builtins-reference.md) paths remain as compatibility indexes.
