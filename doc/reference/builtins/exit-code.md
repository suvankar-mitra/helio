# `exit_code`

`exit_code(code: int) -> void`

Terminates immediately with `code` reduced modulo 256. Later statements do
not run. It is `void`, so a call does not satisfy a non-void return path.
