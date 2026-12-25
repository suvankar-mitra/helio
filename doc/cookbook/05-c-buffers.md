# 05C · Byte buffers and text

A log writer can reuse one buffer for many lines. First learn how to add bytes, then save a finished string before clearing the buffer for the next line.

## Build text incrementally

Use `buffer_new()` for an empty byte buffer or `buffer_with_capacity(n)`
when you can estimate the size in bytes. To choose the arena yourself,
use `buffer_new(memory)` or `buffer_with_capacity(memory, n)`.
The following operations borrow the handle and leave it usable.
`buffer_push` and `buffer_append` add bytes. `buffer_clear` and `buffer_pop`
remove them. `buffer_len`, `buffer_capacity` and `buffer_string` read the buffer.
The handle itself remains move-only when assigned, returned,
or passed to an ordinary `owned[buffer]` parameter.

Growth allocates replacement bytes in the same arena and copies the old
contents. Earlier backing allocations remain until arena exit, which keeps
growth safe without a garbage collector. Use `buffer_clear` to reuse current
capacity. `buffer_push` takes an `int` in `0..255`; invalid literals are
rejected by the checker and invalid dynamic values terminate with a runtime
error. `buffer_pop` removes and returns the last byte, and reports a runtime
error for an empty buffer.

`buffer_string` makes an immutable runtime-owned copy, not a borrowed view.
It is valid after later buffer mutations and after the arena ends. See the
[reusable buffers example](../examples/memory/reusable_buffers.hlo).

### Reuse a growable buffer

When building a message incrementally, repeatedly concatenating strings can
retain earlier versions until the owning arena ends. A mutable byte buffer
can instead be reused, growing its arena-backed storage when it needs more
space. `buffer_push(buffer, byte)` takes a numeric byte, `buffer_append`
appends a whole string, `buffer_len` gives used bytes, and `buffer_capacity`
gives allocated capacity.

```helio
func main() {
    arena memory {
        val buffer = buffer_with_capacity(memory, 2);
        buffer_push(buffer, 72);
        buffer_append(buffer, "elio");
        println(buffer_len(buffer));
        println(buffer_capacity(buffer) >= buffer_len(buffer));
        val saved = buffer_string(buffer);
        println(buffer_pop(buffer));
        println(buffer_string(buffer));
        buffer_clear(buffer);
        buffer_append(buffer, "reused");
        println(buffer_string(buffer));
        println(saved);
    }
}
```

```text
5
true
111
Heli
reused
Helio
```

The byte for `H` is 72, the byte for `o` is 111. Capacity may exceed length, so
the program checks the relationship rather than assuming an exact growth
strategy. `buffer_clear` removes the logical contents without discarding the
current capacity. `buffer_string` copies the contents: `saved` stays `Helio`
even after the buffer changes. Here the buffer binding is a `val` because
the buffer builtins operate on its backing storage without replacing the
handle. An immutable handle is not the same thing as immutable buffer bytes.

Use byte buffers to assemble text and typed arrays to collect values such as
measurements or records. Both can reuse capacity within a short-lived arena.

### Build short-lived messages in an arena

Concatenation and interpolation inside an arena produce immutable strings that
belong to that arena. Use this for messages and labels needed only during one
task. You can print them or pass them to ordinary string parameters while the
arena is active; the compiler prevents saving them outside it.

```helio
func main() {
    arena message {
        val name = "Helio";
        val greeting = "hello, " + name;
        println("$greeting!");
    }
}
```

```text
hello, Helio!
```

The `greeting` bytes are released when `message` ends. A literal such as
`"Helio"` remains an ordinary static string. To keep built text after the
arena exits, construct it outside the arena instead.

## Practice

- Reserve five bytes and append `"Helio"`. Save a snapshot, clear the buffer and append `"Hi"`. Predict the length and capacity before and after clearing.
- Remove bytes until the buffer is empty. Guard each pop with a length check and explain why the snapshot still prints `Helio`.

Next, [manage the lifetime of an entire arena](05-d-advanced-arenas.md).
