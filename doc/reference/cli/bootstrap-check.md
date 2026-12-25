# `helio bootstrap-check`

Runs Stage 0 → Stage 1 → Stage 2 bootstrap verification. It compares compiler
stages on generated C, diagnostics, and native behaviour, and exits nonzero on
a parity failure.

## Example

Run from the repository root. A successful check exits with status zero.

```sh
./helio bootstrap-check
```
