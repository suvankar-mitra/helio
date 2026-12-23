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
