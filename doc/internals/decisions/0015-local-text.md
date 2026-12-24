# 0015 — Infer function-local text storage

Accepted. Supersedes the direct-print restriction of
[0014](0014-function-text.md).

A binding can safely refer to function-owned bytes if no use carries those
bytes beyond the call. Inspect all uses, including indirect ones through
borrowed slices, tagged payloads, mutable aliases and function parameters.
A returned string can be assembled from local inputs because concatenation
and interpolation copy their operands.

Use one arena per marked invocation for eligible string operations, input
and buffer snapshots. Keep explicit arena decisions, diagnostics and
source signatures unchanged. Snapshot bytes remain independent of the
buffer and its arena. Preserve process storage for escaping ordinary text,
unknown retention, unresolved analysis and allocations inside loops.
This can retain more memory than necessary, particularly for overwritten
bindings. Per-iteration reclamation and caller-supplied result destinations
are separate decisions.
