#### handy_string - Lightweight C String Library

handy_string implements fat pointer strings in C using two core structures: read-only views (str_view_t) and fixed-capacity mutable buffers (str_buf_t). 

#### Fat Pointer Strings

Standard C strings (char*) store only the memory address of the first character and rely on a null terminator (\0) to mark the end. This design frequently leads to buffer overflows and O(N) length scans. 

A fat pointer string wraps the memory address alongside its length (and capacity, for mutable buffers) inside a struct, allowing safe, zero-allocation slicing. 

### Standard C String vs. Fat Pointer String

| Feature | Standard C String (`char*`) | Fat Pointer String |
| :--- | :--- | :--- |
| **Length Retrieval** | **O(N)** Must scan sequentially via `strlen`. | **O(1)** Stored directly as metadata. |
| **Slicing / Substrings** | **Hard.** Requires allocating new memory or mutating the string with `\0`. | **Easy.** Adjusts pointer and length without touching memory. |
| **Safety** | **Low.** High risk of buffer overflows and out-of-bounds reads. | **High.** Bounds are checked before reading or writing memory. |
| **Binary Data** | **No.** A `\0` byte truncates the string early. | **Yes.** `str_view_t` handles arbitrary byte lengths safely. |

#### API Summary

##### Types & Macros

* str_view_t — Read-only slice (data pointer and len).
* str_buf_t — Mutable fixed-capacity string buffer (data pointer, len, and cap).
* STR_VIEW(lit) — Creates a str_view_t from a string literal at compile time.
* STR_BUF(cap) — Creates and zeroes a str_buf_t of given capacity at compile time.

##### String Views (str_view_t)

* str_view(str, max_len) — Creates a view from a C string or raw buffer up to max_len (stops at \0 if encountered).
* compare_str_view(a, b) — Lexicographically compares two views, returns -1, 0, or 1.
* str_view_find(haystack, needle) — Finds the first occurrence of needle inside haystack. Returns an **empty** view if not found.
* str_view_between(src, start, end) — Extracts the slice strictly between the start and end delimiter views. Returns an **empty** view if not found.
* str_view_strip(v) — Trims leading and trailing ASCII whitespace (' ', \t, \r, \n, \v, \f). Returns an stripped view.
* str_view_array_fill(arr, cap, src, delim) — Splits src by delim into arr. Returns the token count, or -1 on invalid input/overflow.

##### String Buffers (str_buf_t)

* str_buf_copy(buf, src) — Copies src into buf (handles overlapping self-slices) and null-terminates it. Resets buf and returns false on overflow.
* str_buf_as_view(buf) — Returns a read-only str_view_t pointing to the contents of buf.
* str_buf_to_lower(buf) — Converts to lowercase in place.
* str_buf_to_upper(buf) — Converts to uppercase in place.
* str_buf_append(buf, src) - Appends view to end of buffer. Returns false if any error.

#### How to Link Your Application

Add handy_string.h and handy_string.c to your build, then include the header in your source files: 

```C
#include "handy_string.h"
```

Copy code text to clipboard.

#### Running Test Cases

Run ./test.sh to compile and execute the unit test suite. See test.c for complete usage examples.