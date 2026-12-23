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

The runner reports medians across the requested samples. **Emit C** measures
Helio's frontend and C emission; **C99** measures strict C compilation and
linking of that emitted unit. Each profile reports wall-clock milliseconds,
CPU milliseconds, peak resident memory in KiB, and CPU utilization (CPU time
divided by wall time). **End-to-end build** reports wall time for Helio's
`build` command; its child C compiler is intentionally profiled separately.
**Native run** starts the prebuilt executable after one untimed warm-up and
checks its output on every run. All measurements include process startup.

Peak RSS uses the platform's direct child-process accounting and is normalized
to KiB on macOS and Linux. CPU utilization can exceed 100% if a measured tool
uses multiple cores.

The runner uses `helio build` with its default C compiler flags, which currently
specify no optimization level. Results reflect the current Helio-to-C pipeline
and the selected C compiler. Executables are built in a temporary directory.
