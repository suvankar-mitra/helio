# `file_close`

`file_close(file: int) -> void`

Closes an open stream. Close explicitly to surface flush and close failures;
open streams are also closed at process exit. A closed or invalid identifier
traps.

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
