#ifndef HANDY_STRING_H
#define HANDY_STRING_H

#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

/**
 * A read-only reference to a string slice.
 * Memory belongs to an external owner.
 * Invariant: data == NULL implies len == 0.
 */
typedef struct {
  const char *data;
  size_t len;
} str_view_t;

/**
 * A mutable reference to a string slice.
 * Memory belongs to this struct.
 * Invariant: data == NULL implies len == 0, and len <= capacity.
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

// print view with prefix
void str_view_print(const char *prefix, str_view_t s);
// print buffer with prefix
void str_buf_print(const char *prefix, str_buf_t b);

/**
 * Creates a str_view_t from a null-terminated C-string.
 * Scans for '\0', but reads no more than max_len bytes.
 */
str_view_t view_str(const char *str, size_t max_len);

/**
 * Creates a str_view_t from str_buf_t.
 */
str_view_t view_buf(const str_buf_t *buf);

int compare_view(str_view_t a, str_view_t b);

/**
 * Finds the first occurrence of a needle view in a haystack view.
 * @return A new str_view_t pointing to the match, or an empty view if not found.
 */
str_view_t view_find(str_view_t haystack, str_view_t needle);

/**
 * First found substring between two marker views or an empty view.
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
bool buf_append(str_buf_t *buf, const str_view_t s);

/**
 * Splits a string view into an array of string views using a delimiter view.
 * @param arr Pointer to an array of str_view_t to fill.
 * @return Count of string views in array. -1 if error (e.g., invalid list pointer).
 */
int view_array_fill(str_view_t arr[], size_t arr_size, str_view_t input, str_view_t delim);

#endif // HANDY_STRING_H

#ifdef HANDY_STRING_IMPLEMENTATION

#define ASSERT_VIEW_VALID(v) assert((v).data != NULL || (v).len == 0)
#define ASSERT_BUF_VALID(b)                                                                        \
  do {                                                                                             \
    assert((b) != NULL);                                                                           \
    assert((b)->data != NULL || (b)->len == 0);                                                    \
    assert((b)->len <= (b)->capacity);                                                             \
  } while (0)

void str_view_print(const char *prefix, str_view_t s) {
  const char *p = prefix ? prefix : "";
  if (s.data == NULL || s.len == 0) {
    printf("%s<empty>\n", p);
    return;
  }
  size_t show = s.len < 32 ? s.len : 32;
  printf("%s\"%.*s%s\" (len=%zu)\n", p, (int)show, s.data, s.len > show ? "..." : "", s.len);
}

void str_buf_print(const char *prefix, str_buf_t b) {
  const char *p = prefix ? prefix : "";
  if (b.data == NULL || b.len == 0) {
    printf("%s<empty> (cap=%zu)\n", p, b.capacity);
    return;
  }
  size_t show = b.len < 32 ? b.len : 32;
  printf("%s\"%.*s%s\" (len=%zu, cap=%zu)\n", p, (int)show, b.data, b.len > show ? "..." : "",
         b.len, b.capacity);
}

str_view_t view_str(const char *str, size_t max_len) {
  if (!str) return (str_view_t){.data = NULL, .len = 0};
  size_t l = 0;
  while (l < max_len && str[l] != '\0') {
    l++;
  }
  return (str_view_t){.data = str, .len = l};
}

str_view_t view_buf(const str_buf_t *buf) {
  if (!buf) return (str_view_t){.data = NULL, .len = 0};
  ASSERT_BUF_VALID(buf);
  return (str_view_t){.data = buf->data, .len = buf->len};
}

int compare_view(str_view_t a, str_view_t b) {
  ASSERT_VIEW_VALID(a);
  ASSERT_VIEW_VALID(b);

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
  ASSERT_VIEW_VALID(haystack);
  ASSERT_VIEW_VALID(needle);

  if (needle.len == 0 || needle.len > haystack.len) {
    return (str_view_t){.data = NULL, .len = 0};
  }

  size_t max_idx = haystack.len - needle.len;
  for (size_t i = 0; i <= max_idx; i++) {
    if (memcmp(&haystack.data[i], needle.data, needle.len) == 0) {
      return (str_view_t){.data = &haystack.data[i], .len = needle.len};
    }
  }
  return (str_view_t){.data = NULL, .len = 0};
}

str_view_t view_between(str_view_t s, str_view_t m1, str_view_t m2) {
  ASSERT_VIEW_VALID(s);
  ASSERT_VIEW_VALID(m1);
  ASSERT_VIEW_VALID(m2);

  str_view_t match1 = view_find(s, m1);
  if (match1.len == 0) return (str_view_t){.data = NULL, .len = 0};

  // Advance past the first marker
  const char *start = match1.data + m1.len;
  size_t remaining_len = (s.data + s.len) - start;
  str_view_t remainder = {.data = start, .len = remaining_len};

  // Find the second marker in the remainder
  str_view_t match2 = view_find(remainder, m2);
  if (match2.len == 0) return (str_view_t){.data = NULL, .len = 0};

  // Return the view cleanly pinned between them
  size_t inner_len = match2.data - start;
  return (str_view_t){.data = start, .len = inner_len};
}

void buf_to_upper(str_buf_t *buf) {
  if (!buf) return;
  ASSERT_BUF_VALID(buf);
  for (size_t i = 0; i < buf->len; i++) {
    buf->data[i] = (char)toupper((unsigned char)buf->data[i]);
  }
}

void buf_to_lower(str_buf_t *buf) {
  if (!buf) return;
  ASSERT_BUF_VALID(buf);
  for (size_t i = 0; i < buf->len; i++) {
    buf->data[i] = (char)tolower((unsigned char)buf->data[i]);
  }
}

str_view_t view_strip(str_view_t s) {
  ASSERT_VIEW_VALID(s);
  if (!s.len) return s;

  while (s.len > 0 && isspace((unsigned char)*s.data)) {
    s.data++;
    s.len--;
  }
  while (s.len > 0 && isspace((unsigned char)s.data[s.len - 1])) {
    s.len--;
  }
  return s;
}

bool buf_append(str_buf_t *buf, const str_view_t s) {
  ASSERT_VIEW_VALID(s);
  if (!buf) {
    return false;
  }
  ASSERT_BUF_VALID(buf);

  if (!buf->data || !buf->capacity) {
    return false;
  }

  if (!s.len) {
    return true;
  }

  size_t available = buf->capacity - buf->len;
  if (s.len > available) {
    return false;
  }

  memmove(buf->data + buf->len, s.data, s.len);
  buf->len += s.len;

  return true;
}

int view_array_fill(str_view_t arr[], size_t arr_size, str_view_t input, str_view_t delim) {
  ASSERT_VIEW_VALID(input);
  ASSERT_VIEW_VALID(delim);

  if (!arr || arr_size == 0) {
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

    if (remaining.len == 0) { // empty node at the end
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
