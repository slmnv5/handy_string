# handy_string — Lightweight String Library for C

`handy_string` is a single-header, zero-heap-allocation C library that implements fat-pointer strings using two lightweight structures: read-only slices (`str_view_t`) and fixed-capacity mutable buffers (`str_buf_t`). It eliminates null-terminator (`\0`) reliance, `O(N)` length scans, and common buffer-overflow pitfalls.

Standard C strings (`char *`) store only a starting address and scan sequentially for `\0` to find where the string ends. Fat-pointer strings store the pointer alongside the exact byte length (`len`), enabling safe, zero-copy slicing and full-capacity buffer operations without reserving space for `\0`.

| Feature | Standard C String (`char *`) | Fat Pointer String (`str_view_t` / `str_buf_t`) |
| :--- | :--- | :--- |
| Length Retrieval | O(N) Must scan sequentially via `strlen`. | O(1) Stored directly as metadata. |
| Slicing / Substrings | Hard. Requires heap allocation or mutating with `\0`. | Easy. Adjusts pointer and length without touching memory. |
| Memory Safety | Low. Prone to buffer overflows and out-of-bounds reads. | High. Bounds are verified against explicit capacities and lengths. |
| Binary Data | No. Any `\0` byte truncates the string early. | Yes. Handles arbitrary byte lengths safely, including embedded `\0`. |

---

## Buffers
Use the macro `STR_BUF(size)` and do **not** construct raw structs by hand. The macro guarantees a valid struct (`data == NULL` implies `len == 0`, and `len <= capacity`).

## Views
Use the macro `STR_VIEW("text")` and do **not** construct raw structs by hand. Views may also be initialized with two functions:
* `str_view_t view_str(const char *str, size_t max_len);`
* `str_view_t view_buf(const str_buf_t *buf);`

## Lifetime & Safety Rules
It is unsafe to use a `str_buf_t` or `str_view_t` outside the scope where its underlying data buffer exists:
* **Global lifetime:** Views created from string literals using `STR_VIEW("text")`, global buffers, or views referencing global string variables are safe to use anywhere.
* **Local lifetime:** Stack-allocated buffers (`STR_BUF`) and views referencing local arrays or local buffers must only be used inside the scope where that underlying memory remains valid.

## Quick Start

```c
static void test_demo(void) {
  str_view_t s;
  s = STR_VIEW("  [ user=alice , admin=bob ]  "); // Always use this macro for views
  s = view_strip(s);
  s = view_between(s, STR_VIEW("["), STR_VIEW("]"));

  str_view_t arr[10]; // Target array for splitting
  int count = view_array_fill(arr, sizeof(arr) / sizeof(arr[0]), s, STR_VIEW(","));
  assert(count == 2); // 2 tokens found
  s = view_strip(arr[0]);
  assert(memcmp(s.data, "user=alice", 10) == 0);

  str_buf_t out = STR_BUF(32); // Always use this macro for buffers
  buf_append(&out, STR_VIEW("ACTIVE: "));

  buf_append(&out, s);
  buf_to_upper(&out);
  buf_append(&out, STR_VIEW("\0")); // Append null terminator for printf()

  str_view_t result = view_buf(&out); // Convert buffer to view
  printf("%s\n", result.data); // Output: ACTIVE: USER=ALICE
}
```

## Installation & Setup

1. Copy `handy_string.h` into your project's include directory.
2. Include `handy_string.h` in any source file that needs it.
3. Add `handy_string.c` (shown below) to your project's build/compile command:

```c
#ifdef HANDY_STRING_IMPLEMENTATION
#error "HANDY_STRING_IMPLEMENTATION should be defined only in one C file"
#else
#define HANDY_STRING_IMPLEMENTATION
#include "handy_string.h"
#endif
```

## API Reference

### Macros

* `STR_VIEW(literal)` — Wraps a string literal in a `str_view_t`.
* `STR_BUF(size)` — Creates and zeroes a stack-allocated `str_buf_t` of capacity `size`.
* `ZERO_VIW` - Empty view to avoid NULL data pointer, returned on invalid or empty input

### Views (`str_view_t` — Read-Only Slices)

* `str_view_t view_from_str(s, max_len)` — Returns a view referencing a null-terminated C string `s`, scanning for `\0` up to `max_len` bytes.
* `str_view_t view_from_buf(buf)` — Returns a view referencing the active contents of `buf`.
* `int compare_view(a, b)` — Compares two views; returns `-1`, `0`, or `1`.
* `str_view_t view_find(haystack, needle)` — Returns the first occurrence of `needle` inside `haystack`. Returns an ZERO_VIEW if not found.
* `str_view_t view_between(s, m1, m2)` — Returns the slice from view `s` strictly between markers `m1` and `m2`. Returns ZERO_VIEW if not found.
* `str_view_t view_strip(s)` — Returns parameter `s` with leading and trailing whitespace removed.
* `int view_array_fill(arr, arr_size, input, delim)` — Splits view `input` by view `delim` into `arr`. Returns the token count (`0` on empty input), or `-1` on invalid input or array overflow.

### Buffers (`str_buf_t` — Mutable, Non-Null-Terminated)

* `bool buf_append(buf, s)` — Appends view `s` to `buf`. Returns `false` on invalid arguments or buffer overflow.
* `void buf_to_upper(buf)` — Converts `buf` to ASCII uppercase in place.
* `void buf_to_lower(buf)` — Converts `buf` to ASCII lowercase in place.

## Using with the C Standard Library

Because `str_view_t` and `str_buf_t` are not null-terminated, keep these rules in mind when interacting with standard C functions:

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

Run the test script to compile and execute the test suite:

```sh
./test.sh
```

See `test.c` for unit tests and usage examples.
