# Builtins

Builtins are callable without an import unless marked `math`. Ordinary builtins take only
positional arguments. The [math library](../concepts/math-library.md) also supports named calls for functions defined in Helio.

## Output and process

[print](print.md), [println](println.md), [eprint](eprint.md), [eprintln](eprintln.md),
[int](int.md), [float](float.md),
[arg_count](arg-count.md), [arg_at](arg-at.md), [exit_code](exit-code.md).

## Input and files

[read_line](read-line.md), [read_file](read-file.md), [write_file](write-file.md),
[file_open_read](file-open-read.md), [file_open_write](file-open-write.md),
[file_open_append](file-open-append.md), [file_read_line](file-read-line.md),
[file_write](file-write.md), [file_close](file-close.md).

## Text

[text_byte](text-byte.md), [text_slice](text-slice.md), [parse_int](parse-int.md),
[parse_float](parse-float.md).

## Arena storage

[arena_new](arena-new.md), [arena_destroy](arena-destroy.md),
[array_push](array-push.md), [array_pop](array-pop.md), [array_capacity](array-capacity.md),
[alloc](alloc.md), [slice](slice.md), [relocate](relocate.md), [buffer_new](buffer-new.md),
[buffer_with_capacity](buffer-with-capacity.md), [buffer_len](buffer-len.md),
[buffer_capacity](buffer-capacity.md), [buffer_clear](buffer-clear.md),
[buffer_pop](buffer-pop.md), [buffer_push](buffer-push.md), [buffer_append](buffer-append.md),
[buffer_string](buffer-string.md).

## `import math;`

[sqrt](sqrt.md), [floor](floor.md), [ceil](ceil.md), [round](round.md),
[sin](sin.md), [cos](cos.md), [pow](pow.md), [fabs](fabs.md), [abs_int](abs-int.md),
[min_int](min-int.md), [max_int](max-int.md), [clamp_int](clamp-int.md), [gcd](gcd.md),
[lcm](lcm.md), [isqrt](isqrt.md), and [clamp_float](clamp-float.md).

The compiler's internal bridge functions are intentionally not public language
features; their implementation documentation remains in the source tree.
