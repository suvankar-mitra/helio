# Helio benchmarks

From the repository root, build Helio and run the benchmarks. The POSIX shell
launcher builds a C99 timer using the same `CC` setting as Helio.

```sh
make
sh benchmarks/run.sh
sh benchmarks/run.sh --runs 10
```

Pass `--compiler /path/to/helio` to compare compiler builds. Run both on the same
machine with the same `CC` and sample count.

| Workload | What it exercises | Expected checksum |
| --- | --- | ---: |
| `fibonacci.hlo` | Naive recursive Fibonacci at 33 | 3524578 |
| `array_updates.hlo` | One million bounds-checked updates to an array of structs | 563491624 |
| `mandelbrot.hlo` | Floating-point escape iterations over a 192 × 128 grid | 517027 |

The results are median wall-clock milliseconds. **Emit C** measures Helio's
frontend and C emission. **Build + cc** includes emission, native compilation,
and linking. **Run native** starts the prebuilt executable after one untimed
warm-up and checks its output on every run. All three measurements include
process startup.

The runner uses `helio build` with its default C compiler flags, which currently
specify no optimization level. Results reflect the current Helio-to-C pipeline
and the selected C compiler. Executables are built in a temporary directory.
