# handy_string — Lightweight Fat-Pointer String Library for C

`handy_string` is a single-header, zero-heap-allocation C library that implements fat-pointer strings using two lightweight structures: read-only slices (`str_view_t`) and fixed-capacity mutable buffers (`str_buf_t`). It eliminates null-terminator (`\0`) reliance, `O(N)` length scans, and common buffer-overflow pitfalls.

---

## Why Fat Pointer Strings?

Standard C strings (`char *`) store only a starting address and scan sequentially for `\0` to find where the string ends. Fat-pointer strings store the pointer alongside the exact byte length (`len`), enabling safe, zero-copy slicing and full-capacity buffer operations without reserving space for `\0`.

| Feature | Standard C String (`char *`) | Fat Pointer String (`str_view_t` / `str_buf_t`) |
| :--- | :--- | :--- |
| **Length Retrieval** | **O(N)** Must scan sequentially via `strlen`. | **O(1)** Stored directly as metadata. |
| **Slicing / Substrings** | **Hard.** Requires heap allocation or mutating with `\0`. | **Easy.** Adjusts pointer and length without touching memory. |
| **Memory Safety** | **Low.** Prone to buffer overflows and out-of-bounds reads. | **High.** Bounds are verified against explicit capacities and lengths. |
| **Binary Data** | **No.** Any `\0` byte truncates the string early. | **Yes.** Handles arbitrary byte lengths safely, including embedded `\0`. |

---

## Always Initialize with the Two Helper Macros

**Always use `STR_VIEW` and `STR_BUF` to define views and buffers** rather than constructing raw struct literals by hand. Both macros guarantee valid internal invariants (`data == NULL` implies `len == 0`, and `len <= capacity`) that the library verifies with `assert()`.

### 1. `STR_VIEW(literal)`
Creates a read-only `str_view_t` from a **string literal** at compile time (`O(1)`).
* **Rule:** Pass string literals (`"..."`) only—never `char *` variables. String literals live in static read-only memory for the entire lifetime of the program, so views created with `STR_VIEW` can be safely returned from functions or stored globally.

### 2. `STR_BUF(size)`
Creates a zero-initialized, stack-backed `str_buf_t` with `capacity == size` (all `size` bytes are usable; no byte is reserved for `\0`).
* **Rule (Same-Scope Lifetime):** `STR_BUF(size)` allocates a temporary stack array (`(char[(size)]){0}`) tied to the enclosing `{ ... }` block where it is defined.
* **Safe:** Declaring `str_buf_t buf = STR_BUF(64);` at the top of a function and passing `&buf` **down** into functions.
* **Unsafe:** Returning `STR_BUF(size)` from a function, or assigning `buf = STR_BUF(size);` inside an `if`/`for` block and using `buf` outside that block.

---

## Quick Start

```c
static void test_demo(void) {
  str_view_t s;
  s = STR_VIEW("  [ user=alice , admin=bob ]  "); // Always use this macro for views
  s = view_strip(s);
  s = view_between(s, STR_VIEW("["), STR_VIEW("]"));

  str_view_t arr[10]; // target array for splitting
  int count = view_array_fill(arr, sizeof(arr) / sizeof(arr[0]), s, STR_VIEW(","));
  assert(count == 2); // 2 tokens found
  s = view_strip(arr[0]);
  assert(memcmp(s.data, "user=alice", 10) == 0);

  str_buf_t out = STR_BUF(32); // Always use this macro for buffers
  buf_append(&out, STR_VIEW("ACTIVE: "));

  buf_append(&out, s);
  buf_to_upper(&out);
  buf_append(&out, STR_VIEW("\0")); // Append null terminator for printf()

  str_view_t result = view_buf(&out); // convert buffer to view
  printf("%s\n", result.data); // Output: ACTIVE: USER=ALICE
}
```

## Installation & Setup

`handy_string.h` is a single-header library (stb-style):

1. Copy `handy_string.h` into your project's include directory.
2. Include `"handy_string.h"` in any source file that needs it.
3. In **exactly one** `.c` file (e.g., `handy_string.c`), define `HANDY_STRING_IMPLEMENTATION` before including the header:

```c
#ifdef HANDY_STRING_IMPLEMENTATION
#error "HANDY_STRING_IMPLEMENTATION should be defined only in one C file"
#else
#define HANDY_STRING_IMPLEMENTATION
#include "handy_string.h"
#endif
```

---

## API Reference

### Macros

| Macro | Description |
| :--- | :--- |
| `STR_VIEW(literal)` | Wraps a string literal in a `str_view_t` at compile time (`O(1)`). |
| `STR_BUF(size)` | Creates a zeroed, stack-backed `str_buf_t` of capacity `size` in the current scope. |

### Views (`str_view_t` — Read-Only Slices)

* `view_str(str, max_len)` — Creates a view from a null-terminated C string, scanning for `\0` up to at most `max_len` bytes.
* `view_buf(buf)` — Creates a read-only `str_view_t` referencing the active contents of a `str_buf_t`.
* `compare_view(a, b)` — Lexicographically compares two views; returns `-1`, `0`, or `1`.
* `view_find(haystack, needle)` — Finds the first occurrence of `needle` inside `haystack`. Returns `{NULL, 0}` if not found.
* `view_between(s, m1, m2)` — Extracts the slice from `s` strictly between markers `m1` and `m2`. Returns `{NULL, 0}` if not found.
* `view_strip(s)` — Trims leading and trailing ASCII whitespace (`' '`, `\t`, `\r`, `\n`, `\v`, `\f`) without modifying underlying memory.
* `view_array_fill(arr, arr_size, input, delim)` — Splits `input` by `delim` into `arr`. Returns the token count (`0` on empty input), or `-1` on invalid arguments or array overflow.

### Buffers (`str_buf_t` — Mutable, Non-Null-Terminated)

* `buf_append(buf, s)` — Appends `s` onto `buf` in `O(1)` time (safe for overlapping self-appends via `memmove`). Returns `false` if `buf` is invalid or `s.len` exceeds remaining capacity.
* `buf_to_upper(buf)` — Converts `buf->len` bytes to ASCII uppercase in place.
* `buf_to_lower(buf)` — Converts `buf->len` bytes to ASCII lowercase in place.



### Using it with C Standard Library

Because `str_view_t` and `str_buf_t` are **not** null-terminated, keep these patterns in mind when interacting with standard C functions:

* **Printing with `printf`:** Use the `%.*s` format specifier and cast `len` to `int`:
  ```c
  printf("Slice: %.*s\n", (int)view.len, view.data);
  ```
* **Wrapping external C strings (`argv`, `getenv`, etc.):** Use `view_str(c_str, max_len)` to safely bound the scan length:
  ```c
  str_view_t arg = view_str(argv[1], 256);
  ```
* **Passing to APIs requiring `\0` (e.g., `fopen`, `atoi`):** Append a single `'\0'` byte into a `str_buf_t` before passing `buf.data`:
  ```c
  str_buf_t path = STR_BUF(256);
  if (buf_append(&path, file_slice) && buf_append(&path, STR_VIEW("\0"))) {
      FILE *f = fopen(path.data, "r");
  }
  ```


## Building & Running Tests

Compile with any C99+ compiler (GCC/Clang defaults work with no special flags required):

```sh
./test.sh
```

See `test.c` for complete unit tests and edge-case examples.
