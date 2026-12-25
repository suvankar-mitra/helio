# `file_open_read`

`file_open_read(path: string) -> int`

Opens an existing binary file for [`file_read_line`](file-read-line.md),
returning its stream identifier. NUL paths and open failures trap. Close the
identifier with [`file_close`](file-close.md).

## Example

Given a `notes.txt` whose first line is `hello`, this prints `hello`. An empty file prints `empty file`. Both branches reach the close call.

```helio
func main() {
    val input = file_open_read("notes.txt");
    match file_read_line(input) {
        some(line) { println(line); }
        none { println("empty file"); }
    }
    file_close(input);
}
```

[Complete example](../../examples/io/streaming_files.hlo)
