# `file_read_line`

`file_read_line(file: int) -> option[string]`

Reads the next line from a read stream. Its line and EOF rules match
[`read_line`](read-line.md). A closed, invalid, or write-only identifier traps.

The returned bytes follow the [automatic text storage rules](../concepts/string-interpolation.md#automatic-text-storage).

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
