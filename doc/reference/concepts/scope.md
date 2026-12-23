# Scope

Names live from their declaration to the end of their lexical block. Nested
blocks may shadow an outer name but one scope cannot declare it twice. Function
parameters, `if` branches, loop bodies, match arms, and arenas establish the
relevant scopes. Arena-backed values additionally obey lifetime-depth rules.
