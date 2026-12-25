# Modules

`import math;` exposes the standard math API. A local import loads a
file-relative `.hlo` module and exposes its `pub` declarations through a
basename namespace. Imports are recursive but acyclic; there is no package
manager, runtime loader, or module initialization phase.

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
