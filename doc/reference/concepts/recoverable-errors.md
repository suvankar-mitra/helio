# Recoverable errors

Use `option[T]` for absence and `result[T, E]` for success or a reasoned
failure. Construct variants with `tag` and handle every variant with `match`.
This makes ordinary expected failures explicit in a function's type instead of
using exceptions.
