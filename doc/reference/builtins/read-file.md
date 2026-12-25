# `read_file`

`read_file(path: string) -> string`

Reads a whole binary file. The result preserves NUL bytes and uses
[automatic text storage](../concepts/string-interpolation.md#automatic-text-storage).
A NUL in `path`, inability to seek/read/close, or allocation
failure traps. Relative paths use the process working directory.

## Example

Run in a scratch directory. This creates or replaces `note.txt` and prints `hello`. The file already contains a newline, so `print` avoids adding another.

```helio
func main() {
    write_file("note.txt", "hello\n");
    print(read_file("note.txt"));
}
```

[Complete example](../../examples/io/copy_whole_file.hlo)
