# 0021 — Text in automatic collections

Accepted. Supersedes the element restriction in [0018](0018-local-collections.md).

Copy active text leaves into the backing arena on automatic fill and
proven automatic writes. A fill shares one immutable copy. Unknown owners
keep conservative retention and lexical escape checks. Snapshot dynamic
reads into the consumer's storage, including reads through parameters
and slices. This trades extra copying for independence from the array
lifetime without changing the descriptor ABI. Reuse the recursive return
copier and the existing text placement analysis.
