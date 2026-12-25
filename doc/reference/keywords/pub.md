# `pub`

Exports a top-level function or struct from a local module.

```text
pub func name(...) ...
pub struct Name { ... }
```

Imported declarations are private unless marked `pub`, and callers select them
with the module basename: `tools.format(...)`. `pub` is not valid for local
bindings or imports. See [modules](../concepts/modules.md).

## Example

Save this declaration in `tools.hlo`. The `pub` modifier makes `twice` visible outside the file.

```helio
pub func twice(n: int) -> int {
    n * 2;
}
```

Save the caller beside it in `main.hlo`. Running `helio run main.hlo` prints `8`.
The prefix `tools` comes from the imported filename.

```helio
import "./tools.hlo";

func main() {
    println(tools.twice(4));
}
```

[Complete example](../../examples/modules/main.hlo)
