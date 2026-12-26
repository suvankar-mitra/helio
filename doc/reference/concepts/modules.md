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

Public generic functions and [value structs](../types/structs.md#generic-value-structs)
follow the same visibility rule. A public `Box[T]` in `tools.hlo` can be
constructed as `tools.Box[int] { value: 4 }` and named as `tools.Box[int]`
in a type annotation. A public generic function uses the qualified call
`tools.make(4)`; its type arguments are inferred. Private generic declarations
cannot be used from the importer. See the
[generic module example](../../examples/modules/generic_main.hlo).
