# `file_open_write`

`file_open_write(path: string) -> int`

Creates or truncates a binary file for [`file_write`](file-write.md), returning
its stream identifier. NUL paths and open failures trap. Close it explicitly.

## Example

Run in a scratch directory. Opening for writing replaces `notes.txt`. Close the first stream before reopening for append to keep the first line. The final read prints `one` and `two` on separate lines.

```helio
func main() {
    val first = file_open_write("notes.txt");
    file_write(first, "one\n");
    file_close(first);
    val next = file_open_append("notes.txt");
    file_write(next, "two\n");
    file_close(next);
    print(read_file("notes.txt"));
}
```

[Complete example](../../examples/io/streaming_files.hlo)
