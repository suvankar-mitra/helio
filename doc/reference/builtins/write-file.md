# `write_file`

`write_file(path: string, content: string) -> void`

Creates or truncates a binary file and writes all content bytes, including
NULs. NUL paths and I/O failures trap; a failed write can leave a partial or
truncated target. Relative paths use the process working directory.

## Example

Run in a scratch directory. This creates or replaces `note.txt` and prints `hello`. The file already contains a newline, so `print` avoids adding another.

```helio
func main() {
    write_file("note.txt", "hello\n");
    print(read_file("note.txt"));
}
```

[Complete example](../../examples/io/copy_whole_file.hlo)
