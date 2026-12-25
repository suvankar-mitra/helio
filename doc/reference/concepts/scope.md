# Scope

Names live from their declaration to the end of their lexical block. Nested
blocks may shadow an outer name but one scope cannot declare it twice. Function
parameters, `if` branches, loop bodies, match arms, and arenas establish the
relevant scopes. Arena-backed values additionally obey lifetime-depth rules.

## Example

Inside the branch the new `name` hides the outer one. The two lines print `inner` then `outer`.

```helio
func main() {
    val name = "outer";
    if true {
        val name = "inner";
        println(name);
    }
    println(name);
}
```

[Complete example](../../examples/basics/primitive_values_and_scopes.hlo)
