#ifndef HANDY_STRING_H
#define HANDY_STRING_H

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/**
 * A read-only reference to a string slice.
 * Memory belongs to an external owner.
 * Invariant: data != NULL (empty views point to ""), and len <= PTRDIFF_MAX.
 */
typedef struct {
  const char *data;
  size_t len;
} str_view_t;

/**
 * A mutable reference to a string slice.
 * Memory belongs to this struct.
 * Invariant: data == NULL implies len == 0, and len <= capacity <= PTRDIFF_MAX.
 */
typedef struct {
  char *data;
  size_t len;
  size_t capacity;
} str_buf_t;

// Helper macro for creating string views from literals
#define STR_VIEW(literal) ((str_view_t){.data = ("" literal ""), .len = sizeof(literal) - 1})
// Helper macro for creating string buffers from size. Exists only locally!
#define STR_BUF(size) ((str_buf_t){.data = (char[(size)]){0}, .len = 0, .capacity = (size)})
// Empty view to avoid NULL data pointer, returned when input is incorrect or empty
#define ZERO_VIEW STR_VIEW("")

/**
 * Creates a str_view_t from a null-terminated C-string.
 * Scans for '\0', but reads no more than max_len bytes.
 */
str_view_t view_from_str(const char *str, size_t max_len);

/**
 * Creates a str_view_t from str_buf_t.
 */
str_view_t view_from_buf(const str_buf_t *buf);

int compare_views(str_view_t a, str_view_t b);

/**
 * Finds the first occurrence of a needle view in a haystack view.
 * @return A new str_view_t pointing to the match, or ZERO_VIEW if not found.
 */
str_view_t view_find(str_view_t haystack, str_view_t needle);

/**
 * First found substring between two marker views or ZERO_VIEW.
 * @return A new str_view_t.
 */
str_view_t view_between(str_view_t s, str_view_t m1, str_view_t m2);

void buf_to_upper(str_buf_t *buf);

void buf_to_lower(str_buf_t *buf);

/**
 * Trims leading and trailing whitespace without modifying original memory.
 * @return Stripped input @param s.
 */
str_view_t view_strip(str_view_t s);

/**
 * Appends a string view to a string buffer, updating its length.
 * @return true on success, false on failure/overflow.
 */
bool buf_append(str_buf_t *buf, str_view_t s);

/**
 * Splits a string view into an array of string views using a delimiter view.
 * @param arr Pointer to an array of str_view_t to fill.
 * @return Count of string views in array. -1 if error (e.g., invalid list pointer).
 */
int view_array_fill(str_view_t arr[], size_t arr_size, str_view_t input, str_view_t delim);

#endif // HANDY_STRING_H

#ifdef HANDY_STRING_IMPLEMENTATION

// Validates and normalizes a view in place.
// Returns true if valid (including {NULL, 0} normalized to ZERO_VIEW).
// Returns false if corrupted (e.g., {NULL, >0} or negative size wrap-around) after resetting to
// ZERO_VIEW.
static inline bool is_valid_view(str_view_t *v) {
  if (!v) {
    return false;
  }
  if (v->data == NULL) {
    bool was_empty = (v->len == 0);
    *v = ZERO_VIEW;
    return was_empty;
  }
  if (v->len > (size_t)PTRDIFF_MAX) {
    *v = ZERO_VIEW;
    return false;
  }
  return true;
}

// Validates that a buffer pointer and its capacity/length invariants are safe.
static inline bool is_valid_buf(const str_buf_t *b) {
  if (!b || !b->data || b->capacity == 0) {
    return false;
  }
  if (b->capacity > (size_t)PTRDIFF_MAX || b->len > b->capacity) {
    return false;
  }
  return true;
}

str_view_t view_from_str(const char *str, size_t max_len) {
  if (!str || max_len > (size_t)PTRDIFF_MAX) {
    return ZERO_VIEW;
  }
  size_t l = 0;
  while (l < max_len && str[l] != '\0') {
    l++;
  }
  return (str_view_t){.data = str, .len = l};
}

str_view_t view_from_buf(const str_buf_t *buf) {
  if (!is_valid_buf(buf)) {
    return ZERO_VIEW;
  }
  return (str_view_t){.data = buf->data, .len = buf->len};
}

int compare_views(str_view_t a, str_view_t b) {
  if (!is_valid_view(&a)) a = ZERO_VIEW;
  if (!is_valid_view(&b)) b = ZERO_VIEW;

  size_t min_len = (a.len < b.len) ? a.len : b.len;
  if (min_len > 0) {
    int cmp = memcmp(a.data, b.data, min_len);
    if (cmp != 0) {
      return (cmp < 0) ? -1 : 1;
    }
  }

  if (a.len != b.len) {
    return (a.len < b.len) ? -1 : 1;
  }
  return 0;
}

str_view_t view_find(str_view_t haystack, str_view_t needle) {
  if (!is_valid_view(&haystack) || !is_valid_view(&needle)) {
    return ZERO_VIEW;
  }
  if (needle.len == 0 || needle.len > haystack.len) {
    return ZERO_VIEW;
  }

  size_t max_idx = haystack.len - needle.len;
  for (size_t i = 0; i <= max_idx; i++) {
    if (memcmp(&haystack.data[i], needle.data, needle.len) == 0) {
      return (str_view_t){.data = &haystack.data[i], .len = needle.len};
    }
  }
  return ZERO_VIEW;
}

str_view_t view_between(str_view_t s, str_view_t m1, str_view_t m2) {
  if (!is_valid_view(&s) || !is_valid_view(&m1) || !is_valid_view(&m2)) {
    return ZERO_VIEW;
  }

  str_view_t match1 = view_find(s, m1);
  if (match1.len == 0) {
    return ZERO_VIEW;
  }

  const char *start = match1.data + m1.len;
  size_t remaining_len = (size_t)((s.data + s.len) - start);
  str_view_t remainder = {.data = start, .len = remaining_len};

  str_view_t match2 = view_find(remainder, m2);
  if (match2.len == 0) {
    return ZERO_VIEW;
  }

  size_t inner_len = (size_t)(match2.data - start);
  return (str_view_t){.data = start, .len = inner_len};
}

void buf_to_upper(str_buf_t *buf) {
  if (!is_valid_buf(buf)) {
    return;
  }
  for (size_t i = 0; i < buf->len; i++) {
    buf->data[i] = (char)toupper((unsigned char)buf->data[i]);
  }
}

void buf_to_lower(str_buf_t *buf) {
  if (!is_valid_buf(buf)) {
    return;
  }
  for (size_t i = 0; i < buf->len; i++) {
    buf->data[i] = (char)tolower((unsigned char)buf->data[i]);
  }
}

str_view_t view_strip(str_view_t s) {
  if (!is_valid_view(&s) || s.len == 0) {
    return ZERO_VIEW;
  }
  while (s.len > 0 && isspace((unsigned char)*s.data)) {
    s.data++;
    s.len--;
  }
  while (s.len > 0 && isspace((unsigned char)s.data[s.len - 1])) {
    s.len--;
  }
  return (s.len == 0) ? ZERO_VIEW : s;
}

bool buf_append(str_buf_t *buf, str_view_t s) {
  if (!is_valid_buf(buf) || !is_valid_view(&s)) {
    return false;
  }
  if (s.len == 0) {
    return true;
  }
  if (s.len > buf->capacity - buf->len) {
    return false;
  }
  memmove(buf->data + buf->len, s.data, s.len);
  buf->len += s.len;
  return true;
}

int view_array_fill(str_view_t arr[], size_t arr_size, str_view_t input, str_view_t delim) {
  if (!arr || arr_size == 0 || arr_size > (size_t)PTRDIFF_MAX) {
    return -1;
  }
  if (!is_valid_view(&input) || !is_valid_view(&delim)) {
    return -1;
  }
  if (input.len == 0) {
    return 0;
  }

  int count = 0;
  if (delim.len == 0) {
    arr[count++] = input;
    return count;
  }

  str_view_t remaining = input;
  while (1) {
    if ((size_t)count >= arr_size) {
      return -1;
    }

    if (remaining.len == 0) {
      arr[count++] = (str_view_t){.data = remaining.data, .len = 0};
      return count;
    }

    str_view_t found = view_find(remaining, delim);
    if (found.len == 0) {
      arr[count++] = remaining;
      break;
    }
    str_view_t chunk = {.data = remaining.data, .len = (size_t)(found.data - remaining.data)};
    arr[count++] = chunk;
    size_t consumed = chunk.len + delim.len;
    remaining.data += consumed;
    remaining.len -= consumed;
  }
  return count;
}

#endif // HANDY_STRING_IMPLEMENTATION
