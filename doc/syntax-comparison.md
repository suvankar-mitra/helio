# Syntax comparison

Each version sums the integers from 1 up to a limit of 5, excluding the limit,
and prints `10`. The examples show typed parameters, immutable bindings,
mutable accumulators, range loops, and return values.

### C

```c
#include <stdio.h>
int sum(int limit) {
    int total = 0;
    for (int i = 1; i < limit; ++i) {
        total += i;
    }
    return total;
}
int main(void) {
    const int limit = 5;
    printf("%d\n", sum(limit));
    return 0;
}
```

### Rust

```rust
fn sum(limit: i32) -> i32 {
    let mut total = 0;
    for i in 1..limit {
        total += i;
    }
    total
}
fn main() {
    let limit = 5;
    println!("{}", sum(limit));
}
```

### Kotlin

```kotlin
fun sum(limit: Int): Int {
    var total = 0
    for (i in 1 until limit) {
        total += i
    }
    return total
}
fun main() {
    val limit = 5
    println(sum(limit))
}
```

### Java

```java
class Main {
    static int sum(int limit) {
        int total = 0;
        for (int i = 1; i < limit; ++i) {
            total += i;
        }
        return total;
    }
    public static void main(String[] args) {
        final int limit = 5;
        System.out.println(sum(limit));
    }
}
```

### Helio

```helio
func sum(limit: int) -> int {
    var total = 0;
    for i in 1..limit {
        total += i;
    }
    total;
}
func main() {
    val limit = 5;
    println(sum(limit));
}
```

