# Semantic analysis

`compiler/checker.hlo` contains the hosted semantic traversal. `stage0/checker.c` supplies C-owned storage and operations exposed through `compiler_check_*` bridge functions. This division is deliberate: policy is progressively self-hosted while the seed retains a compact object model and operations Helio cannot yet express.

## Responsibilities

The checker resolves names in lexical scope, creates/checks bindings, tracks mutability and moves, validates operators and expression types, checks statements and result paths, resolves calls (including named arguments and defaults), validates interpolation, and applies arena escape/provenance rules. It selects array specializations before emission. C still interns types, creates concrete specializations, snapshots move state, validates declarations/layout, discovers the entry point, and stores typed AST/call-slot/symbol records.

`CheckContext` carries the current result type, function, loop state, scope depth, and loop depth. Scope snapshots are supplied as an innermost-first name list for hosted lookup; do not treat this bridge representation as a public name-resolution algorithm.

After type layout, the shared checker selects eligible result signatures
and traces text uses back to producers. The hosted `native_text_use`
policy classifies builtin arguments. The C seed has an equivalent policy.
See the [memory model](memory-model.md) for placement and fallback rules.

## Key invariants

- A use resolves to the nearest binding and `val` is never assigned.
- Types are exact except for deliberately supported open-array acceptance.
- Call binding detects positional/named ordering errors, duplicate or unknown names, missing parameters, and default type errors before C emission.
- `break` and `continue` require loop context; function returns must agree with the declared result.
- A moved `owned[T]` cannot be read again. Views are read-only aliases.
- Scoped data cannot escape to a shallower target; a scoped function result must name an appropriate `in` arena parameter.
- `relocate(inner, outer)` consumes an active inner arena capability, re-homes
  scoped provenance to its direct enclosing owner, and rejects subsequent
  source use before C emission.

Semantic errors are reported through the common diagnostic route and must prevent `cc` invocation. Add both a positive behavior case and the smallest span-checked rejection to `tests/suite.sh` when changing a checker rule. Consult the user-facing [concept reference](../reference/concepts/README.md) for contracts; do not let this implementation page become a competing specification.
