# Recoverable errors

Use `option[T]` for absence and `result[T, E]` for success or a reasoned
failure. Construct variants with `tag` and handle every variant with `match`.
This makes ordinary expected failures explicit in a function's type instead of
using exceptions.

An explicit `? else return` fallback follows the same [fresh owned result
rules](arenas-and-lifetimes.md#returning-fresh-owned-collections) as other
returns. An error propagated by `?` cannot carry an automatic collection
or its slice out of a function. A scoped error payload requires proof
of the declared arena association.
