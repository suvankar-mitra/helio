# `import`

Loads `math` or a file-relative Helio module before declarations.

```text
import math;
import "./relative/file.hlo";
```

Imports appear before the first declaration. Local paths begin with `./` or
`../`, end in `.hlo`, and resolve from the importing file. They are checked
once, cannot form cycles, and expose only `pub` declarations through the file
basename namespace. Only the root file may define `main`.

See [modules](../concepts/modules.md).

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
