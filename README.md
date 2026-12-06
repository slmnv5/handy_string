# handy_string - Lightweight C String Library

`handy_string` implements fat pointer strings in C using read-only string slices (`str_view_t`) paired with caller-owned character arrays (`char[]`) and explicit lengths—avoiding null-terminated strings (`\0`) entirely.

### Fat Pointer Strings

Standard C strings (`char*`) store only the memory address of the first character and rely on a null terminator (`\0`) to mark the end. This design frequently leads to buffer overflows, off-by-one bugs, and `O(N)` length scans.

A fat pointer string wraps the memory address alongside its exact byte length inside a struct, allowing safe, zero-allocation slicing and full-capacity array operations without reserving space for `\0`.

### Standard C String vs. Fat Pointer String

| Feature | Standard C String (`char*`) | Fat Pointer String (`str_view_t`) |
| :--- | :--- | :--- |
| **Length Retrieval** | **O(N)** Must scan sequentially via `strlen`. | **O(1)** Stored directly as metadata. |
| **Slicing / Substrings** | **Hard.** Requires allocating memory or mutating the string with `\0`. | **Easy.** Adjusts pointer and length without touching memory. |
| **Safety** | **Low.** High risk of buffer overflows and out-of-bounds reads. | **High.** Bounds are checked against explicit capacities and lengths. |
| **Binary Data** | **No.** A `\0` byte truncates the string early. | **Yes.** Handles arbitrary byte lengths safely, including `\0`. |

### API Summary

##### Types & Macros

* `str_view_t` — Read-only slice (`data` pointer and `len`).
* `STR_VIEW(literal)` — Creates a `str_view_t` from a string literal at compile time (`O(1)`). Only pass string literals (`"..."`), not `char*` variables.

##### String Views (`str_view_t`)

* `str_view_str(str, max_len)` — Creates a view from a null-terminated C string, scanning for `\0` up to at most `max_len` bytes.
* `str_view_arr(arr, len)` — Creates a view from a raw character array of exact byte length `len` (does not stop at `\0`).
* `compare_str_view(a, b)` — Lexicographically compares two views; returns `-1`, `0`, or `1`.
* `str_view_find(haystack, needle)` — Finds the first occurrence of `needle` inside `haystack`. Returns an **empty** view (`{NULL, 0}`) if not found.
* `str_view_between(src, m1, m2)` — Extracts the slice strictly between markers `m1` and `m2`. Returns an **empty** view (`{NULL, 0}`) if not found.
* `str_view_strip(view)` — Trims leading and trailing ASCII whitespace (`' '`, `\t`, `\r`, `\n`, `\v`, `\f`). Returns a stripped view.
* `str_view_array_fill(arr, arr_size, input, delim)` — Splits `input` by `delim` into `arr`. Returns the token count (`0` on empty input), or `-1` on invalid input/overflow.

##### Character Array Operations (`char[]` — No Null-Terminators)

* `str_view_copy(dest, capacity, src, out_len)` — Copies `src` into `dest` (handles overlapping self-slices) without writing `\0`, and writes the copied byte count to `*out_len` (if non-NULL). Returns `false` on overflow or invalid `dest`.
* `str_view_append(dest, capacity, cur_len, src)` — Appends `src` onto `dest` at `*cur_len` in `O(1)` time without writing `\0`, and updates `*cur_len`. Returns `false` on overflow or invalid arguments.
* `str_to_lower(array, len)` — Converts `len` bytes of `array` to lowercase in place.
* `str_to_upper(array, len)` — Converts `len` bytes of `array` to uppercase in place.

#### How to Link Your Application

Add `handy_string.h` and `handy_string.c` to your build, then include the header in your source files:

```c
#include "handy_string.h"
```

#### Running Test Cases

Run `./test.sh` to compile and execute the unit test suite. See `test.c` for complete usage examples.
