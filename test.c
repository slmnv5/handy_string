#include "handy_string.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// ============================================================================
// 1. View Creation & Comparison
// ============================================================================

static void test_str_view_creation(void) {
  const char raw[] = {'A', 'B', 'C', 'D'};

  // Compile-time literal macro
  str_view_t v = STR_VIEW("Hello");
  assert(v.len == 5);
  assert(memcmp(v.data, "Hello", 5) == 0);

  // str_view_str: stops at '\0' or max_len
  assert(str_view_str("a\0b", 3).len == 1);
  assert(str_view_str("abcdef", 3).len == 3);
  assert(str_view_str("abc", 0).len == 0);
  v = str_view_str(NULL, 100);
  assert(v.data == NULL);
  assert(v.len == 0);

  // str_view_arr: exact length, ignores embedded '\0'
  assert(str_view_arr(raw, 4).len == 4);
  assert(str_view_arr("a\0b", 3).len == 3);
  assert(str_view_arr("abc", 0).len == 0);
  v = str_view_arr(NULL, 100);
  assert(v.data == NULL);
  assert(v.len == 0);
}

static void test_compare_str_view(void) {
  str_view_t nil = {NULL, 0};

  assert(compare_str_view(STR_VIEW("app"), str_view_str("app", 5)) == 0);
  assert(compare_str_view(STR_VIEW("app"), str_view_arr("app", 3)) == 0);
  assert(compare_str_view(nil, STR_VIEW("")) == 0);
  assert(compare_str_view(STR_VIEW("app"), STR_VIEW("apple")) == -1);
  assert(compare_str_view(STR_VIEW("apple"), STR_VIEW("app")) == 1);
  assert(compare_str_view(STR_VIEW("\x7F"), STR_VIEW("\x80")) == -1);
}

// ============================================================================
// 2. Searching, Slicing & Splitting (Read-Only)
// ============================================================================

static void test_str_view_find(void) {
  str_view_t nil = {NULL, 0};
  str_view_t haystack = STR_VIEW("ababa");

  str_view_t match = str_view_find(haystack, STR_VIEW("ba"));
  assert(match.len == 2);
  assert((match.data - haystack.data) == 1);

  assert(str_view_find(haystack, haystack).data == haystack.data);
  assert(str_view_find(haystack, STR_VIEW("ababab")).data == NULL);
  assert(str_view_find(haystack, STR_VIEW("")).data == NULL);
  assert(str_view_find(nil, STR_VIEW("a")).data == NULL);
}

static void test_str_view_between(void) {
  str_view_t v = str_view_between(STR_VIEW("Data [TARGET] end"), STR_VIEW("["), STR_VIEW("]"));
  assert(v.len == 6);
  assert(memcmp(v.data, "TARGET", 6) == 0);

  // Adjacent markers yield 0 length
  v = str_view_between(STR_VIEW("[]"), STR_VIEW("["), STR_VIEW("]"));
  assert(v.data != NULL);
  assert(v.len == 0);

  // Reversed or missing markers return NULL
  assert(str_view_between(STR_VIEW("]a["), STR_VIEW("["), STR_VIEW("]")).data == NULL);
  assert(str_view_between(STR_VIEW("[abc"), STR_VIEW("["), STR_VIEW("]")).data == NULL);
}

static void test_str_view_strip(void) {
  str_view_t nil = {NULL, 0};

  str_view_t v = str_view_strip(STR_VIEW(" \t\r\nClean data\v\f "));
  assert(v.len == 10);
  assert(memcmp(v.data, "Clean data", 10) == 0);

  assert(str_view_strip(STR_VIEW("   \t\n  ")).len == 0);
  assert(str_view_strip(nil).len == 0);
}

static void test_str_view_array_fill(void) {
  str_view_t arr[4];
  int count;

  // Empty input yields 0 items
  assert(str_view_array_fill(arr, 4, STR_VIEW(""), STR_VIEW(",")) == 0);
  assert(str_view_array_fill(arr, 4, (str_view_t){NULL, 0}, STR_VIEW(",")) == 0);

  // Multi-char delimiter split
  count = str_view_array_fill(arr, 4, STR_VIEW("user||pass||admin"), STR_VIEW("||"));
  assert(count == 3);
  assert(arr[0].len == 4);
  assert(memcmp(arr[2].data, "admin", 5) == 0);

  // Consecutive delimiters yield empty views
  count = str_view_array_fill(arr, 4, STR_VIEW(",,,"), STR_VIEW(","));
  assert(count == 4);
  assert(arr[0].len == 0);
  assert(arr[3].len == 0);

  // Missing delimiter yields 1 token
  count = str_view_array_fill(arr, 4, STR_VIEW("NoDelim"), STR_VIEW(","));
  assert(count == 1);
  assert(arr[0].len == 7);

  // Capacity overflow and NULL guards
  assert(str_view_array_fill(arr, 2, STR_VIEW("1,2,3"), STR_VIEW(",")) == -1);
  assert(str_view_array_fill(NULL, 4, STR_VIEW("a,b"), STR_VIEW(",")) == -1);
}

// ============================================================================
// 3. Array Copy, Append & In-Place Mutation (No Null-Terminators)
// ============================================================================

static void test_str_view_copy(void) {
  str_view_t nil = {NULL, 0};
  char buf[8];
  size_t len = 99;

  // Full 8-byte capacity fit (no NUL byte reserved or written)
  assert(str_view_copy(buf, sizeof(buf), STR_VIEW("12345678"), &len));
  assert(len == 8);
  assert(memcmp(buf, "12345678", 8) == 0);

  // Overlapping self-slice
  str_view_t slice = str_view_arr(buf + 5, 3);
  assert(str_view_copy(buf, sizeof(buf), slice, &len));
  assert(len == 3);
  assert(memcmp(buf, "678", 3) == 0);

  // Overflow fails without modifying len
  assert(!str_view_copy(buf, sizeof(buf), STR_VIEW("123456789"), &len));
  assert(len == 3);

  // NULL/empty source sets out_len = 0
  assert(str_view_copy(buf, sizeof(buf), nil, &len));
  assert(len == 0);
  assert(str_view_copy(buf, sizeof(buf), STR_VIEW(""), NULL));

  // NULL/zero-capacity guards
  assert(!str_view_copy(NULL, 8, STR_VIEW("a"), &len));
  assert(!str_view_copy(buf, 0, STR_VIEW("a"), &len));
}

static void test_str_view_append(void) {
  str_view_t nil = {NULL, 0};
  char buf[8];
  size_t len = 0;

  // Append to empty array
  assert(str_view_append(buf, sizeof(buf), &len, STR_VIEW("abc")));
  assert(len == 3);
  assert(memcmp(buf, "abc", 3) == 0);

  // Overlapping self-append (memmove safety)
  assert(str_view_append(buf, sizeof(buf), &len, str_view_arr(buf, len)));
  assert(len == 6);
  assert(memcmp(buf, "abcabc", 6) == 0);

  // Append up to exact 8-byte capacity (6 + 2 = 8 bytes)
  assert(str_view_append(buf, sizeof(buf), &len, STR_VIEW("de")));
  assert(len == 8);
  assert(memcmp(buf, "abcabcde", 8) == 0);

  // Overflow fails and preserves existing content & length
  assert(!str_view_append(buf, sizeof(buf), &len, STR_VIEW("f")));
  assert(len == 8);
  assert(memcmp(buf, "abcabcde", 8) == 0);

  // Empty or NULL source succeeds as no-op
  str_view_t empty_between = str_view_between(STR_VIEW("[]"), STR_VIEW("["), STR_VIEW("]"));
  assert(str_view_append(buf, sizeof(buf), &len, empty_between));
  assert(str_view_append(buf, sizeof(buf), &len, STR_VIEW("")));
  assert(str_view_append(buf, sizeof(buf), &len, nil));
  assert(len == 8);

  // Invalid args / out-of-bounds cur_len guards
  assert(!str_view_append(NULL, 8, &len, STR_VIEW("a")));
  assert(!str_view_append(buf, 8, NULL, STR_VIEW("a")));
  size_t bad_len = 9;
  assert(!str_view_append(buf, 8, &bad_len, STR_VIEW("a")));
}

static void test_str_case_conversion(void) {
  char buf[] = {'a', '\xFF', 'z', '!', '\0', 'b'};

  str_to_upper(NULL, 5);
  str_to_lower(NULL, 5);

  // Processes exact len regardless of embedded '\0'
  str_to_upper(buf, sizeof(buf));
  assert(memcmp(buf, "A\xFFZ!\0B", sizeof(buf)) == 0);

  str_to_lower(buf, sizeof(buf));
  assert(memcmp(buf, "a\xFFz!\0b", sizeof(buf)) == 0);
}

// ============================================================================
// Entry Point
// ============================================================================

int main(void) {
  test_str_view_creation();
  test_compare_str_view();
  test_str_view_find();
  test_str_view_between();
  test_str_view_strip();
  test_str_view_array_fill();
  test_str_view_copy();
  test_str_view_append();
  test_str_case_conversion();

  printf("All tests passed!\n");
  return 0;
}
