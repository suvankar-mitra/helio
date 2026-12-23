# `file_close`

`file_close(file: int) -> void`

Closes an open stream. Close explicitly to surface flush and close failures;
open streams are also closed at process exit. A closed or invalid identifier
traps.
