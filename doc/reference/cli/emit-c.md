# `helio emit-c`

```text
helio emit-c file.hlo
```

Type-checks a program and writes generated C99 to stdout without invoking a C
compiler. Compile output independently with C99 headers from `runtime/` and
link `-lm` when using C math functions.
