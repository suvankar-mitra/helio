# 0018 — Function storage for local collections

Accepted. Extends [0015](0015-local-text.md).

An omitted arena on a native collection constructor selects the current
function's private arena, even inside a lexical arena. Record the form on
the checked call and keep the original operands and builtin signatures.
A handle needs a live arena even when initially empty because growth uses
the descriptor's arena. Share the function cleanup already used by text.

This storage has no source name and cannot establish an explicit lifetime
contract. Keep moves, views and existing explicit calls unchanged. Restrict
automatic arrays to copyable elements without text until stores and reads
can preserve the lifetime of nested bytes. Loop allocations accumulate
until function exit. Use explicit iteration arenas for bounded scratch work.
