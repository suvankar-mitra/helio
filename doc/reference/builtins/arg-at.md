# `arg_at`

`arg_at(index: int) -> string`

Returns the zero-based native-program argument excluding the executable name.
Negative and one-past-end indices trap; an explicit empty argument returns an
empty string.
