#ifndef HANDY_STRING_H
#define HANDY_STRING_H

#include <ctype.h>
#include <stdbool.h>
#include <string.h>

/**
 * A read-only reference to a string slice.
 * Memory belongs to an external owner.
 */
typedef struct {
  const char *data;
  size_t len;
} str_view_t;

// Helper macro for creating string views from literals
#define STR_VIEW(literal) ((str_view_t){.data = ("" literal ""), .len = sizeof(literal) - 1})

/**
 * Creates a str_view_t from a null-terminated C-string.
 * Scans for '\0', but reads no more than max_len bytes.
 */
str_view_t str_view_str(const char *str, size_t max_len);

/**
 * Creates a str_view_t from a raw char array of exact length len (ignores '\0').
 */
str_view_t str_view_arr(const char arr[], size_t len);

int compare_str_view(str_view_t a, str_view_t b);

/**
 * Finds the first occurrence of a needle view in a haystack view.
 * @return A new str_view_t pointing to the match, or an empty view if not found.
 */
str_view_t str_view_find(str_view_t haystack, str_view_t needle);

/**
 * Copies a read-only view into a mutable char array (no null-terminator written).
 * @param out_len Optional pointer receiving the number of bytes copied.
 * @return true on success, false on failure/overflow.
 */
bool str_view_copy(char dest[], size_t capacity, str_view_t src, size_t *out_len);

/**
 * First found substring between two marker views or an empty view.
 * @return A new str_view_t.
 */
str_view_t str_view_between(str_view_t src, str_view_t m1, str_view_t m2);

void str_to_upper(char array[], size_t len);

void str_to_lower(char array[], size_t len);

/**
 * Trims leading and trailing whitespace without modifying original memory.
 * @return Stripped input @param view.
 */
str_view_t str_view_strip(str_view_t view);

/**
 * Appends a read-only string view onto a mutable char array at *cur_len (no null-terminator).
 * Updates *cur_len on success.
 * @return true on success, false on failure/overflow.
 */
bool str_view_append(char dest[], size_t capacity, size_t *cur_len, const str_view_t src);

/**
 * Splits a string view into an array of string views using a delimiter view.
 * @param arr Pointer to an array of str_view_t to fill.
 * @return Count of string views in array. -1 if error (e.g., invalid list pointer).
 */
int str_view_array_fill(str_view_t arr[], size_t arr_size, str_view_t input, str_view_t delim);

#endif // HANDY_STRING_H

#ifdef HANDY_STRING_IMPLEMENTATION

str_view_t str_view_str(const char *str, size_t max_len) {
  if (!str) return (str_view_t){.data = NULL, .len = 0};
  size_t l = 0;
  while (l < max_len && str[l] != '\0') {
    l++;
  }
  return (str_view_t){.data = str, .len = l};
}

str_view_t str_view_arr(const char arr[], size_t len) {
  if (!arr) return (str_view_t){.data = NULL, .len = 0};
  return (str_view_t){.data = arr, .len = len};
}

int compare_str_view(str_view_t a, str_view_t b) {
  size_t a_len = (a.data == NULL) ? 0 : a.len;
  size_t b_len = (b.data == NULL) ? 0 : b.len;
  size_t min_len = (a_len < b_len) ? a_len : b_len;

  if (min_len > 0) {
    int cmp = memcmp(a.data, b.data, min_len);
    if (cmp != 0) {
      return (cmp < 0) ? -1 : 1;
    }
  }

  if (a_len != b_len) {
    return (a_len < b_len) ? -1 : 1;
  }
  return 0;
}

str_view_t str_view_find(str_view_t haystack, str_view_t needle) {
  if (haystack.data == NULL || needle.data == NULL || needle.len == 0 ||
      needle.len > haystack.len) {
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

bool str_view_copy(char dest[], size_t capacity, str_view_t src, size_t *out_len) {
  if (dest == NULL || capacity == 0) {
    return false;
  }

  if (src.data == NULL || src.len == 0) {
    if (out_len) *out_len = 0;
    return true;
  }

  if (src.len > capacity) {
    return false;
  }

  memmove(dest, src.data, src.len);
  if (out_len) *out_len = src.len;
  return true;
}

str_view_t str_view_between(str_view_t src, str_view_t m1, str_view_t m2) {
  str_view_t match1 = str_view_find(src, m1);
  if (match1.len == 0) return (str_view_t){.data = NULL, .len = 0};

  // Advance past the first marker
  const char *start = match1.data + m1.len;
  size_t remaining_len = (src.data + src.len) - start;
  str_view_t remainder = {.data = start, .len = remaining_len};

  // Find the second marker in the remainder
  str_view_t match2 = str_view_find(remainder, m2);
  if (match2.len == 0) return (str_view_t){.data = NULL, .len = 0};

  // Return the view cleanly pinned between them
  size_t inner_len = match2.data - start;
  return (str_view_t){.data = start, .len = inner_len};
}

void str_to_upper(char array[], size_t len) {
  if (!array) return;
  for (size_t i = 0; i < len; i++) {
    array[i] = (char)toupper((unsigned char)array[i]);
  }
}

void str_to_lower(char array[], size_t len) {
  if (!array) return;
  for (size_t i = 0; i < len; i++) {
    array[i] = (char)tolower((unsigned char)array[i]);
  }
}

str_view_t str_view_strip(str_view_t view) {
  if (!view.data) return view;

  while (view.len > 0 && isspace((unsigned char)*view.data)) {
    view.data++;
    view.len--;
  }
  while (view.len > 0 && isspace((unsigned char)view.data[view.len - 1])) {
    view.len--;
  }
  return view;
}

bool str_view_append(char dest[], size_t capacity, size_t *cur_len, const str_view_t src) {
  if (!dest || !cur_len || *cur_len > capacity) {
    return false;
  }

  if (!src.data || src.len == 0) {
    return true;
  }

  size_t available = capacity - *cur_len;
  if (src.len > available) {
    return false;
  }

  memmove(dest + *cur_len, src.data, src.len);
  *cur_len += src.len;

  return true;
}

int str_view_array_fill(str_view_t arr[], size_t arr_size, str_view_t input, str_view_t delim) {
  if (!arr || arr_size == 0) {
    return -1;
  }

  if (!input.data || input.len == 0) {
    return 0;
  }

  int count = 0;
  if (delim.len == 0 || !delim.data) {
    arr[count++] = input;
    return (int)count;
  }
  str_view_t remaining = input;
  while (1) {
    if ((size_t)count >= arr_size) {
      return -1;
    }

    if (remaining.len == 0 || !remaining.data) { // empty node at the end
      arr[count++] = (str_view_t){.data = remaining.data, .len = 0};
      return count;
    }

    str_view_t found = str_view_find(remaining, delim);

    if (found.len == 0 || !found.data) {
      arr[count++] = remaining;
      break;
    }

    str_view_t chunk = {.data = remaining.data, .len = found.data - remaining.data};
    arr[count++] = chunk;

    size_t consumed = chunk.len + delim.len;
    remaining.data += consumed;

    remaining.len -= consumed;
  }

  return count;
}

#endif // HANDY_STRING_IMPLEMENTATION
