#ifndef HELIO_RT_H
#define HELIO_RT_H

#include <inttypes.h>
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *data;
    size_t len;
} HString;

// These are private lowering results for the fallible text builtins.  The
// generated program immediately converts them to its concrete option[T].
typedef struct { bool ok; int64_t value; } HCheckedInt;
typedef struct { bool ok; HString value; } HCheckedString;
typedef struct { bool ok; double value; } HCheckedFloat;

typedef union HAllocation {
    union HAllocation *next;
    long double alignment;
    int64_t integer_alignment;
    void *pointer_alignment;
} HAllocation;

typedef struct HArena HArena;

typedef struct {
    char *data;
    size_t len, capacity;
} HBuffer;

/* User-visible byte buffers are arena-owned handles.  Replacement backing
   stores deliberately remain in their arena until its lexical exit. */
typedef struct {
    char *data;
    size_t len, capacity;
    HArena *arena;
} HByteBuffer;

typedef struct HArenaChunk {
    struct HArenaChunk *next;
    unsigned char *data;
    size_t used, capacity;
} HArenaChunk;

struct HArena {
    struct HArena *outer;
    struct HArena *newer;
    HArenaChunk *chunks;
    /* A consumed arena forwards future buffer growth to its new owner. */
    struct HArena *forward;
    /* Consumed arena records reclaimed when this owner is destroyed. */
    struct HArena *relocated;
};

typedef struct {
    const unsigned char *data;
    size_t len, stride;
    size_t capacity;
    HArena *arena;
} HView;

typedef struct HFileStream {
    struct HFileStream *next;
    FILE *file;
    int64_t id;
    bool readable, writable;
} HFileStream;

#if defined(HELIO_RUNTIME_DEFINE)
HAllocation *h_allocations;
HArena *h_arenas;
int h_argc;
char **h_argv;
HFileStream *h_file_streams;
int64_t h_next_file_stream;
#elif defined(HELIO_RUNTIME_SHARED)
extern HAllocation *h_allocations;
extern HArena *h_arenas;
extern int h_argc;
extern char **h_argv;
extern HFileStream *h_file_streams;
extern int64_t h_next_file_stream;
#else
static HAllocation *h_allocations;
static HArena *h_arenas;
static int h_argc;
static char **h_argv;
static HFileStream *h_file_streams;
static int64_t h_next_file_stream;
#endif

static inline void h_fail(const char *message) {
    fprintf(stderr, "%s\n", message);
    exit(1);
}

static inline HArena *h_arena_init(void) {
    HArena *arena = malloc(sizeof(*arena));
    if (!arena) h_fail("out of memory");
    *arena = (HArena){.outer = h_arenas};
    if (h_arenas) h_arenas->newer = arena;
    h_arenas = arena;
    return arena;
}

static inline void h_arena_reset(HArena *arena) {
    while (arena->chunks) {
        HArenaChunk *chunk = arena->chunks;
        arena->chunks = chunk->next;
        free(chunk->data);
        free(chunk);
    }
}

static inline HArena *h_arena_take(HArena **slot) {
    HArena *owner = *slot;
    *slot = NULL;
    return owner;
}

/* Creation order is independent of lexical nesting and ownership transfers. */
static inline void h_arena_unlink(HArena *arena) {
    if (arena->newer) arena->newer->outer = arena->outer;
    else h_arenas = arena->outer;
    if (arena->outer) arena->outer->newer = arena->newer;
    arena->outer = arena->newer = NULL;
}

static inline void h_arena_destroy(HArena *arena) {
    if (!arena) return;
    h_arena_unlink(arena);
    h_arena_reset(arena);
    while (arena->relocated) {
        HArena *relocated = arena->relocated;
        arena->relocated = relocated->relocated;
        free(relocated);
    }
    free(arena);
}

/* Promote an active inner arena into its enclosing owner. Chunks are linked,
   never copied, so existing owned handles and views keep stable addresses. */
static inline void h_arena_relocate(HArena *source, HArena *destination) {
    if (!source || !destination || source == destination || source->forward || destination->forward)
        h_fail("invalid arena relocation");
    if (source->chunks) {
        HArenaChunk *tail = source->chunks;
        while (tail->next) tail = tail->next;
        tail->next = destination->chunks;
        destination->chunks = source->chunks;
        source->chunks = NULL;
    }
    HArena *tail = source;
    while (tail->relocated) tail = tail->relocated;
    tail->relocated = destination->relocated;
    destination->relocated = source;
    source->forward = destination;
    h_arena_unlink(source);
}

// malloc aligns the chunk base for C99 object types. alignment is an
// offset multiple that preserves the alignment required by the object.
static inline void *h_arena_alloc(HArena *arena, size_t size, size_t alignment) {
    while (arena->forward) arena = arena->forward;
    HArenaChunk *chunk = arena->chunks;
    if (!size || !alignment) h_fail("internal error: invalid arena allocation");
    if (chunk) {
        size_t remainder = chunk->used % alignment;
        size_t padding = remainder ? alignment - remainder : 0;
        size_t available = chunk->capacity - chunk->used;
        if (padding <= available && size <= available - padding) {
            size_t offset = chunk->used + padding;
            chunk->used = offset + size;
            return chunk->data + offset;
        }
    }

    size_t capacity = size < 4096 ? 4096 : size;
    chunk = malloc(sizeof(*chunk));
    if (!chunk) h_fail("out of memory");
    unsigned char *data = malloc(capacity);
    if (!data) {
        free(chunk);
        h_fail("out of memory");
    }
    *chunk = (HArenaChunk){arena->chunks, data, size, capacity};
    arena->chunks = chunk;
    return data;
}

static inline HView h_arena_fill(HArena *arena, int64_t count, const void *initial,
                                 size_t stride, const char *message) {
    if (count < 0 || !stride || (uint64_t)count > SIZE_MAX / stride) h_fail(message);
    if (!count) return (HView){NULL, 0, stride, 0, arena};
    // An element's size preserves its alignment, just as it does in an array.
    unsigned char *data = h_arena_alloc(arena, (size_t)count * stride, stride);
    for (size_t i = 0; i < (size_t)count; i++) memcpy(data + i * stride, initial, stride);
    return (HView){data, (size_t)count, stride, (size_t)count, arena};
}

static inline void h_array_push(HView *array, const void *item, const char *message) {
    if (array->len == array->capacity) {
        size_t limit = SIZE_MAX / array->stride;
        if (limit > INT64_MAX) limit = INT64_MAX;
        if (array->len >= limit) h_fail(message);
        size_t capacity = array->len ? array->len : 1;
        if (array->len) capacity = capacity > limit / 2 ? limit : capacity * 2;
        unsigned char *data = h_arena_alloc(array->arena, capacity * array->stride, array->stride);
        // Existing slices retain their old allocation until arena teardown.
        if (array->len) memcpy(data, array->data, array->len * array->stride);
        array->data = data;
        array->capacity = capacity;
    }
    memcpy((unsigned char *)array->data + array->len * array->stride, item, array->stride);
    array->len++;
}

static inline void h_array_pop(HView *array, void *result, const char *message) {
    if (!array->len) h_fail(message);
    array->len--;
    memcpy(result, array->data + array->len * array->stride, array->stride);
}

static inline HView h_view_slice(HView view, int64_t start, int64_t end, const char *message) {
    if (start < 0 || end < start || (uint64_t)end > view.len) h_fail(message);
    if (start) view.data += (size_t)start * view.stride;
    view.len = (size_t)(end - start);
    return view;
}

static inline const unsigned char *h_view_at(HView view, int64_t index, const char *message) {
    if (index < 0 || (uint64_t)index >= view.len) h_fail(message);
    return view.data + (size_t)index * view.stride;
}

static inline void h_view_read(HView view, int64_t index, void *result, const char *message) {
    memcpy(result, h_view_at(view, index, message), view.stride);
}

// Only checked owned-buffer writes use this address. The backing arena is mutable.
static inline void *h_owned_at(HView owned, int64_t index, const char *message) {
    return (void *)h_view_at(owned, index, message);
}

static inline void h_cleanup(void) {
    while (h_arenas) h_arena_destroy(h_arenas);
    while (h_file_streams) {
        HFileStream *stream = h_file_streams;
        h_file_streams = stream->next;
        fclose(stream->file);
        free(stream);
    }
    while (h_allocations) {
        HAllocation *allocation = h_allocations;
        h_allocations = allocation->next;
        free(allocation);
    }
}

static inline void h_start(int argc, char **argv) {
    h_argc = argc;
    h_argv = argv;
    if (atexit(h_cleanup) != 0) h_fail("cannot register runtime cleanup");
}

static inline HString h_string(const char *data, size_t len) {
    return (HString){data, len};
}

static inline char *h_allocate(size_t len) {
    if (len > SIZE_MAX - sizeof(HAllocation) - 1) h_fail("string too large");
    HAllocation *allocation = malloc(sizeof(*allocation) + len + 1);
    if (!allocation) h_fail("out of memory");
    allocation->next = h_allocations;
    h_allocations = allocation;
    char *data = (char *)(allocation + 1);
    data[len] = '\0';
    return data;
}

static inline int64_t h_text_size(HString text) {
    if (text.len > INT64_MAX) h_fail("string too large");
    return (int64_t)text.len;
}

static inline int64_t h_text_byte(HString text, int64_t index) {
    if (index < 0 || (uint64_t)index >= text.len) h_fail("string byte index out of bounds");
    return (unsigned char)text.data[index];
}

// A byte slice borrows the source allocation and need not end in a NUL.
static inline HString h_text_slice(HString text, int64_t start, int64_t end) {
    if (start < 0 || end < start || (uint64_t)end > text.len)
        h_fail("string slice out of bounds");
    return h_string(text.data + start, (size_t)(end - start));
}

static inline HCheckedInt h_text_byte_checked(HString text, int64_t index) {
    if (index < 0 || (uint64_t)index >= text.len) return (HCheckedInt){false, 0};
    return (HCheckedInt){true, (unsigned char)text.data[index]};
}

static inline HCheckedString h_text_slice_checked(HString text, int64_t start, int64_t end) {
    if (start < 0 || end < start || (uint64_t)end > text.len)
        return (HCheckedString){false, h_string("", 0)};
    return (HCheckedString){true, h_string(text.data + start, (size_t)(end - start))};
}

// Numeric text is deliberately strict: no whitespace, prefixes, or trailing
// bytes are accepted.  Copying gives strto* a NUL terminator even for slices.
static inline bool h_text_is_decimal(HString text) {
    if (!text.len) return false;
    size_t i = 0;
    if (text.data[i] == '+' || text.data[i] == '-') {
        if (++i == text.len) return false;
    }
    for (; i < text.len; i++)
        if (text.data[i] < '0' || text.data[i] > '9') return false;
    return true;
}

static inline HCheckedInt h_parse_int(HString text) {
    if (!h_text_is_decimal(text)) return (HCheckedInt){false, 0};
    char *terminated = h_allocate(text.len);
    memcpy(terminated, text.data, text.len);
    errno = 0;
    char *end = NULL;
    intmax_t value = strtoimax(terminated, &end, 10);
    if (errno == ERANGE || end != terminated + text.len || value < INT64_MIN || value > INT64_MAX)
        return (HCheckedInt){false, 0};
    return (HCheckedInt){true, (int64_t)value};
}

static inline bool h_text_is_decimal_float(HString text) {
    if (!text.len) return false;
    size_t i = 0;
    if (text.data[i] == '+' || text.data[i] == '-') {
        if (++i == text.len) return false;
    }
    size_t digits = 0;
    while (i < text.len && text.data[i] >= '0' && text.data[i] <= '9') {
        i++;
        digits++;
    }
    if (i < text.len && text.data[i] == '.') {
        i++;
        while (i < text.len && text.data[i] >= '0' && text.data[i] <= '9') {
            i++;
            digits++;
        }
    }
    if (!digits) return false;
    if (i < text.len && (text.data[i] == 'e' || text.data[i] == 'E')) {
        i++;
        if (i < text.len && (text.data[i] == '+' || text.data[i] == '-')) i++;
        size_t exponent = 0;
        while (i < text.len && text.data[i] >= '0' && text.data[i] <= '9') {
            i++;
            exponent++;
        }
        if (!exponent) return false;
    }
    return i == text.len;
}

static inline HCheckedFloat h_parse_float(HString text) {
    if (!h_text_is_decimal_float(text))
        return (HCheckedFloat){false, 0.0};
    char *terminated = h_allocate(text.len);
    memcpy(terminated, text.data, text.len);
    errno = 0;
    char *end = NULL;
    double value = strtod(terminated, &end);
    if (end == terminated || end != terminated + text.len || errno == ERANGE || !isfinite(value))
        return (HCheckedFloat){false, 0.0};
    return (HCheckedFloat){true, value};
}

static inline char *h_text_storage(HArena *arena, size_t len) {
    if (!arena) return h_allocate(len);
    if (len == SIZE_MAX) h_fail("string too large");
    char *data = h_arena_alloc(arena, len + 1, 1);
    data[len] = 0;
    return data;
}

/* A NULL result destination requests the process lifetime for retained data. */
static inline HString h_result_copy(HArena *destination, HString value) {
    if (!value.len) return h_string("", 0);
    char *data = h_text_storage(destination, value.len);
    memcpy(data, value.data, value.len);
    return h_string(data, value.len);
}

static inline void h_buffer_reserve_in(HArena *arena, HBuffer *buffer, size_t extra) {
    if (extra > SIZE_MAX - buffer->len) h_fail("buffer too large");
    size_t needed = buffer->len + extra;
    if (needed <= buffer->capacity) return;
    size_t capacity = buffer->capacity ? buffer->capacity : 64;
    while (capacity < needed) {
        if (capacity > SIZE_MAX / 2) {
            capacity = needed;
            break;
        }
        capacity *= 2;
    }
    char *data = h_text_storage(arena, capacity);
    if (buffer->len) memcpy(data, buffer->data, buffer->len);
    buffer->data = data;
    buffer->capacity = capacity;
}

static inline void h_buffer_reserve(HBuffer *buffer, size_t extra) {
    h_buffer_reserve_in(NULL, buffer, extra);
}

static inline void h_buffer_push(HBuffer *buffer, const void *data, size_t len) {
    h_buffer_reserve(buffer, len);
    if (len) memcpy(buffer->data + buffer->len, data, len);
    buffer->len += len;
}

static inline HByteBuffer *h_byte_buffer(HView handle) {
    if (handle.len != 1 || handle.stride != sizeof(HByteBuffer) || !handle.data)
        h_fail("invalid buffer handle");
    return (HByteBuffer *)(void *)handle.data;
}

static inline void h_byte_buffer_reserve(HByteBuffer *buffer, size_t extra) {
    if (extra > SIZE_MAX - buffer->len) h_fail("buffer length overflow");
    size_t needed = buffer->len + extra;
    if (needed <= buffer->capacity) return;
    size_t capacity = buffer->capacity ? buffer->capacity : 64;
    while (capacity < needed) {
        if (capacity > SIZE_MAX / 2) { capacity = needed; break; }
        capacity *= 2;
    }
    char *data = h_arena_alloc(buffer->arena, capacity, 1);
    if (buffer->len) memcpy(data, buffer->data, buffer->len);
    buffer->data = data;
    buffer->capacity = capacity;
}

static inline HView h_buffer_with_capacity(HArena *arena, int64_t capacity) {
    if (!arena) h_fail("invalid buffer arena");
    if (capacity < 0 || (uint64_t)capacity > SIZE_MAX) h_fail("invalid buffer capacity");
    HByteBuffer *buffer = h_arena_alloc(arena, sizeof(*buffer), sizeof(*buffer));
    *buffer = (HByteBuffer){NULL, 0, 0, arena};
    if (capacity) {
        buffer->data = h_arena_alloc(arena, (size_t)capacity, 1);
        buffer->capacity = (size_t)capacity;
    }
    return (HView){.data = (const unsigned char *)buffer, .len = 1, .stride = sizeof(*buffer)};
}

static inline HView h_buffer_new(HArena *arena) { return h_buffer_with_capacity(arena, 0); }
static inline int64_t h_buffer_len(HView handle) {
    HByteBuffer *buffer = h_byte_buffer(handle);
    if (buffer->len > INT64_MAX) h_fail("buffer length overflow");
    return (int64_t)buffer->len;
}
static inline int64_t h_buffer_capacity(HView handle) {
    HByteBuffer *buffer = h_byte_buffer(handle);
    if (buffer->capacity > INT64_MAX) h_fail("buffer capacity overflow");
    return (int64_t)buffer->capacity;
}
static inline void h_buffer_clear(HView handle) { h_byte_buffer(handle)->len = 0; }
static inline int64_t h_buffer_pop(HView handle) {
    HByteBuffer *buffer = h_byte_buffer(handle);
    if (!buffer->len) h_fail("cannot pop an empty buffer");
    return (unsigned char)buffer->data[--buffer->len];
}
static inline void h_buffer_push_byte(HView handle, int64_t byte) {
    if (byte < 0 || byte > 255) h_fail("buffer byte must be in 0..255");
    HByteBuffer *buffer = h_byte_buffer(handle);
    h_byte_buffer_reserve(buffer, 1);
    buffer->data[buffer->len++] = (char)byte;
}
static inline void h_buffer_append_text(HView handle, HString text) {
    HByteBuffer *buffer = h_byte_buffer(handle);
    h_byte_buffer_reserve(buffer, text.len);
    if (text.len) memcpy(buffer->data + buffer->len, text.data, text.len);
    buffer->len += text.len;
}
/* This is a copy into the runtime's immutable string allocation domain, so it
   stays valid after later buffer mutations and after its arena is destroyed. */
static inline HString h_buffer_string_in(HArena *arena, HView handle) {
    HByteBuffer *buffer = h_byte_buffer(handle);
    char *copy = h_text_storage(arena, buffer->len);
    if (buffer->len) memcpy(copy, buffer->data, buffer->len);
    return h_string(copy, buffer->len);
}

static inline HString h_buffer_string(HView handle) { return h_buffer_string_in(NULL, handle); }

enum { H_FORMAT_SIZE = 64 };

static inline HString h_format_int(char *storage, int64_t value) {
    int length = snprintf(storage, H_FORMAT_SIZE, "%" PRId64, value);
    if (length < 0 || length >= H_FORMAT_SIZE) h_fail("cannot format int");
    return h_string(storage, (size_t)length);
}

static inline HString h_format_float(char *storage, double value) {
    int length = snprintf(storage, H_FORMAT_SIZE, "%.17g", value);
    if (length < 0 || length >= H_FORMAT_SIZE) h_fail("cannot format float");
    return h_string(storage, (size_t)length);
}

static inline HString h_format_bool(bool value) {
    return value ? h_string("true", 4) : h_string("false", 5);
}

// Parts can borrow literals, local formatting storage, or existing strings.
// Only the owned copy may leave the generated expression.
static inline HString h_interpolate(const HString *parts, size_t count) {
    size_t length = 0;
    for (size_t i = 0; i < count; i++) {
        if (parts[i].len > SIZE_MAX - length) h_fail("string too large");
        length += parts[i].len;
    }
    HBuffer result = {.data = h_allocate(length), .capacity = length};
    for (size_t i = 0; i < count; i++) h_buffer_push(&result, parts[i].data, parts[i].len);
    return h_string(result.data, result.len);
}

/* Temporary text is immutable like ordinary HString text, but its bytes are
   reclaimed with the supplied lexical arena. */
static inline HString h_interpolate_in(HArena *arena, const HString *parts, size_t count) {
    if (!arena) return h_interpolate(parts, count);
    size_t length = 0;
    for (size_t i = 0; i < count; i++) {
        if (parts[i].len > SIZE_MAX - length) h_fail("string too large");
        length += parts[i].len;
    }
    char *data = h_arena_alloc(arena, length ? length : 1, 1);
    size_t offset = 0;
    for (size_t i = 0; i < count; i++) {
        if (parts[i].len) memcpy(data + offset, parts[i].data, parts[i].len);
        offset += parts[i].len;
    }
    return h_string(data, length);
}

static inline HString h_concat(HString lhs, HString rhs) {
    if (lhs.len > SIZE_MAX - rhs.len) h_fail("string too large");
    size_t len = lhs.len + rhs.len;
    char *data = h_allocate(len);
    memcpy(data, lhs.data, lhs.len);
    memcpy(data + lhs.len, rhs.data, rhs.len);
    return h_string(data, len);
}

static inline HString h_concat_in(HArena *arena, HString lhs, HString rhs) {
    if (!arena) return h_concat(lhs, rhs);
    if (lhs.len > SIZE_MAX - rhs.len) h_fail("string too large");
    size_t len = lhs.len + rhs.len;
    char *data = h_arena_alloc(arena, len ? len : 1, 1);
    if (lhs.len) memcpy(data, lhs.data, lhs.len);
    if (rhs.len) memcpy(data + lhs.len, rhs.data, rhs.len);
    return h_string(data, len);
}

static inline int h_compare(HString lhs, HString rhs) {
    size_t prefix = lhs.len < rhs.len ? lhs.len : rhs.len;
    int order = memcmp(lhs.data, rhs.data, prefix);
    return order ? order : (lhs.len > rhs.len) - (lhs.len < rhs.len);
}

static inline void h_print_to(FILE *stream, HString value, const char *message) {
    if (fwrite(value.data, 1, value.len, stream) != value.len) h_fail(message);
}

static inline void h_print_string(HString value) { h_print_to(stdout, value, "cannot write stdout"); }
static inline void h_eprint_string(HString value) { h_print_to(stderr, value, "cannot write stderr"); }
static inline void h_print_int(int64_t value) {
    char storage[H_FORMAT_SIZE];
    h_print_string(h_format_int(storage, value));
}
static inline void h_eprint_int(int64_t value) {
    char storage[H_FORMAT_SIZE];
    h_eprint_string(h_format_int(storage, value));
}
static inline void h_print_float(double value) {
    char storage[H_FORMAT_SIZE];
    h_print_string(h_format_float(storage, value));
}
static inline void h_eprint_float(double value) {
    char storage[H_FORMAT_SIZE];
    h_eprint_string(h_format_float(storage, value));
}
static inline void h_print_bool(bool value) { h_print_string(h_format_bool(value)); }
static inline void h_eprint_bool(bool value) { h_eprint_string(h_format_bool(value)); }
static inline void h_newline(void) { h_print_string(h_string("\n", 1)); }
static inline void h_enewline(void) { h_eprint_string(h_string("\n", 1)); }

static inline HCheckedString h_read_stream_line(HArena *arena, FILE *stream, const char *message) {
    HBuffer line = {0};
    int byte;
    while ((byte = fgetc(stream)) != EOF) {
        if (byte == '\n') return (HCheckedString){true, h_string(line.data ? line.data : "", line.len)};
        h_buffer_reserve_in(arena, &line, 1);
        line.data[line.len++] = (char)(unsigned char)byte;
    }
    if (ferror(stream)) h_fail(message);
    if (!line.len) return (HCheckedString){false, h_string("", 0)};
    return (HCheckedString){true, h_string(line.data, line.len)};
}

static inline HCheckedString h_read_line_in(HArena *arena) {
    return h_read_stream_line(arena, stdin, "cannot read stdin");
}
static inline HCheckedString h_read_line(void) { return h_read_line_in(NULL); }

static inline const char *h_path_in(HArena *arena, HString path) {
    if (memchr(path.data, 0, path.len)) h_fail("file path contains a NUL byte");
    char *terminated = h_text_storage(arena, path.len);
    memcpy(terminated, path.data, path.len);
    return terminated;
}
static inline const char *h_path(HString path) { return h_path_in(NULL, path); }

static inline HFileStream *h_file_stream(int64_t id) {
    for (HFileStream *stream = h_file_streams; stream; stream = stream->next) {
        if (stream->id == id) return stream;
    }
    h_fail("invalid or closed file stream");
    return NULL;
}

static inline int64_t h_file_open(HString path, const char *mode, bool readable, bool writable) {
    FILE *file = fopen(h_path(path), mode);
    if (!file) h_fail("cannot open file stream");
    if (h_next_file_stream == INT64_MAX) h_fail("too many file streams");
    HFileStream *stream = malloc(sizeof(*stream));
    if (!stream) {
        fclose(file);
        h_fail("out of memory");
    }
    stream->next = h_file_streams;
    stream->file = file;
    stream->id = ++h_next_file_stream;
    stream->readable = readable;
    stream->writable = writable;
    h_file_streams = stream;
    return stream->id;
}

static inline int64_t h_file_open_read(HString path) { return h_file_open(path, "rb", true, false); }
static inline int64_t h_file_open_write(HString path) { return h_file_open(path, "wb", false, true); }
static inline int64_t h_file_open_append(HString path) { return h_file_open(path, "ab", false, true); }

static inline HCheckedString h_file_read_line_in(HArena *arena, int64_t id) {
    HFileStream *stream = h_file_stream(id);
    if (!stream->readable) h_fail("file stream is not open for reading");
    return h_read_stream_line(arena, stream->file, "cannot read file stream");
}
static inline HCheckedString h_file_read_line(int64_t id) { return h_file_read_line_in(NULL, id); }

static inline void h_file_write(int64_t id, HString content) {
    HFileStream *stream = h_file_stream(id);
    if (!stream->writable) h_fail("file stream is not open for writing");
    if (fwrite(content.data, 1, content.len, stream->file) != content.len)
        h_fail("cannot write file stream");
}

static inline void h_file_close(int64_t id) {
    HFileStream **link = &h_file_streams;
    while (*link && (*link)->id != id) link = &(*link)->next;
    if (!*link) h_fail("invalid or closed file stream");
    HFileStream *stream = *link;
    *link = stream->next;
    int result = fclose(stream->file);
    free(stream);
    if (result != 0) h_fail("cannot close file stream");
}

static inline HString h_read_file_in(HArena *arena, HString path) {
    FILE *file = fopen(h_path_in(arena, path), "rb");
    if (!file) h_fail("cannot open input file");
    if (fseek(file, 0, SEEK_END) != 0) h_fail("cannot seek input file");
    long size = ftell(file);
    if (size < 0 || (uintmax_t)size > SIZE_MAX || fseek(file, 0, SEEK_SET) != 0)
        h_fail("cannot determine input file size");
    char *data = h_text_storage(arena, (size_t)size);
    if (fread(data, 1, (size_t)size, file) != (size_t)size) h_fail("cannot read input file");
    if (fclose(file) != 0) h_fail("cannot close input file");
    return h_string(data, (size_t)size);
}
static inline HString h_read_file(HString path) { return h_read_file_in(NULL, path); }

static inline void h_write_file(HString path, HString content) {
    FILE *file = fopen(h_path(path), "wb");
    if (!file) h_fail("cannot open output file");
    if (fwrite(content.data, 1, content.len, file) != content.len) h_fail("cannot write output file");
    if (fclose(file) != 0) h_fail("cannot close output file");
}

static inline int64_t h_arg_count(void) { return h_argc > 0 ? h_argc - 1 : 0; }

static inline HString h_arg_at(int64_t index) {
    if (index < 0 || index >= h_arg_count()) h_fail("argument index out of bounds");
    const char *arg = h_argv[index + 1];
    return h_string(arg, strlen(arg));
}

static inline int h_status(int64_t code) { return (int)((uint64_t)code & 255); }
static inline void h_exit_code(int64_t code) { exit(h_status(code)); }

static inline size_t h_index(int64_t index, size_t len, const char *message) {
    if (index < 0 || (uint64_t)index >= len) h_fail(message);
    return (size_t)index;
}

static inline int64_t h_add(int64_t a, int64_t b, const char *message) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) h_fail(message);
    return a + b;
}

static inline int64_t h_sub(int64_t a, int64_t b, const char *message) {
    if ((b > 0 && a < INT64_MIN + b) || (b < 0 && a > INT64_MAX + b)) h_fail(message);
    return a - b;
}

static inline int64_t h_mul(int64_t a, int64_t b, const char *message) {
    if ((a > 0 && ((b > 0 && a > INT64_MAX / b) || (b < 0 && b < INT64_MIN / a))) ||
        (a < 0 && ((b > 0 && a < INT64_MIN / b) || (b < 0 && a < INT64_MAX / b))))
        h_fail(message);
    return a * b;
}

static inline int64_t h_div(int64_t a, int64_t b, const char *message) {
    if (b == 0 || (a == INT64_MIN && b == -1)) h_fail(message);
    return a / b;
}

static inline int64_t h_mod(int64_t a, int64_t b, const char *message) {
    if (b == 0 || (a == INT64_MIN && b == -1)) h_fail(message);
    return a % b;
}

static inline double h_float_from_int(int64_t value) { return (double)value; }

static inline int64_t h_int_from_float(double value) {
    if (!isfinite(value) || value < (double)INT64_MIN || value >= 9223372036854775808.0)
        h_fail("numeric conversion out of range");
    return (int64_t)value;
}

static inline int64_t h_shl(int64_t value, int64_t count, const char *message) {
    if (count < 0 || count >= 64) h_fail(message);
    if (count != 0 && (value > (INT64_MAX >> count) || value < (INT64_MIN >> count))) h_fail(message);
    return (int64_t)((uint64_t)value << count);
}

static inline int64_t h_shr(int64_t value, int64_t count, const char *message) {
    if (count < 0 || count >= 64) h_fail(message);
    if (count == 0) return value;
    uint64_t bits = (uint64_t)value >> count;
    if (value < 0) bits |= (~UINT64_C(0)) << (64 - count);
    return (int64_t)bits;
}

#endif
