# `helio run`

```text
helio run file.hlo
```

Builds a temporary native executable, runs it without extra program arguments,
and removes the temporary executable afterward.

## Example

Run the [greeting](../../examples/basics/hello_world.hlo) from the repository root to print `Hello, Helio!`.

```sh
./helio run doc/examples/basics/hello_world.hlo
```
