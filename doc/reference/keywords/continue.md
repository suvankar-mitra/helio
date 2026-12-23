# `continue`

Skips the remainder of the nearest loop iteration.

```text
continue ";"
```

It is valid only inside a loop, has no label or value, and requires a
semicolon. A range loop advances its index; a condition loop reevaluates its
condition. Arenas crossed by the transfer are torn down.

```helio
func main() { for i in 0..3 { if i == 1 { continue; } println(i); } }
```
