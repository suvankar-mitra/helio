# `pub`

Exports a top-level function or struct from a local module.

```text
pub func name(...) ...
pub struct Name { ... }
```

Imported declarations are private unless marked `pub`, and callers select them
with the module basename: `tools.format(...)`. `pub` is not valid for local
bindings or imports. See [modules](../concepts/modules.md).
