# 08 · Local modules

Local modules share source without a package manager, runtime linker, or
initialization system. Compilation still produces one C99 translation unit and
one native executable.

## A small module

Declarations are private by default. Export the intentional API with `pub`.

```helio
// math_utils.hlo
pub func gcd(a: int, b: int) -> int {
    var left = a;
    var right = b;
    for right != 0 { val next = left % right; left = right; right = next; }
    left;
}
```

Import a relative path and use the basename without `.hlo` as its namespace:

```helio
import "./math_utils.hlo";

func main() {
    println(math_utils.gcd(12, 18));
}
```

Run the complete pair with `./helio run doc/examples/modules/main.hlo`.

## Public structs

`pub struct` exports both a type and its ordinary named-field constructor:

```helio
import "./shapes.hlo";

func main() {
    val point = shapes.Point { x: 3, y: 4 };
    println(point.x + point.y);
}
```

## Resolution and limits

- Imports precede declarations. `import math;` remains unqualified and fully
  compatible.
- Local paths start with `./` or `../`, end in `.hlo`, and resolve from the
  importing file. Their basenames must be Helio identifiers and become module
  names.
- A module is parsed and checked once. Duplicate imports/basenames and cycles
  are errors, as are unknown modules/exports and private-member access.
- Only the root source file can define `main`; imported declarations are never
  injected into the unqualified scope.
- Imported C function symbols include the module basename, preventing C name
  collisions. Diagnostics retain the path and span of the relevant source.

There are intentionally no aliases, package search paths, selective imports,
cyclic interfaces, module variables, or dynamic loading. 
