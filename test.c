#include "handy_string.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// ============================================================================
// 0. README demo
// ============================================================================

static void test_demo(void) {
  str_view_t s;
  s = STR_VIEW("  [ user=alice , admin=bob ]  ");
  s = view_strip(s);
  s = view_between(s, STR_VIEW("["), STR_VIEW("]"));

  str_view_t arr[10];
  int count = view_array_fill(arr, sizeof(arr) / sizeof(arr[0]), s, STR_VIEW(","));
  assert(count == 2); // 2 tokens
  s = view_strip(arr[0]);
  assert(memcmp(s.data, "user=alice", 10) == 0);

  str_buf_t out = STR_BUF(32);
  buf_append(&out, STR_VIEW("ACTIVE: "));

  buf_append(&out, s);
  buf_to_upper(&out);
  buf_append(&out, STR_VIEW("\0")); // Append null terminator for printing

  str_view_t result = view_from_buf(&out);
  printf("%s\n", result.data); // Output: ACTIVE: USER=ALICE
}

// ============================================================================
// 1. View & Buffer Creation & Comparison
// ============================================================================

static void test_view_creation(void) {
  // Compile-time literal macro
  str_view_t v = STR_VIEW("Hello");
  assert(v.len == 5);
  assert(memcmp(v.data, "Hello", 5) == 0);

  // view_str: stops at '\0' or max_len
  assert(view_from_str("a\0b", 3).len == 1);
  assert(view_from_str("abcdef", 3).len == 3);
  assert(view_from_str("abc", 0).len == 0);
  v = view_from_str(NULL, 100);
  assert(v.data == ZERO_VIEW.data);
  assert(v.len == 0);

  // view_buf: creates view from str_buf_t
  str_buf_t buf = STR_BUF(8);
  assert(view_from_buf(&buf).data == buf.data);
  assert(view_from_buf(&buf).len == 0);

  buf_append(&buf, STR_VIEW("a\0b"));
  v = view_from_buf(&buf);
  assert(v.data == buf.data);
  assert(v.len == 3);

  v = view_from_buf(NULL);
  assert(v.data == NULL);
  assert(v.len == 0);
}

static void test_compare_view(void) {
  str_view_t nil = {NULL, 0};

  assert(compare_views(STR_VIEW("app"), view_from_str("app", 5)) == 0);
  assert(compare_views(nil, STR_VIEW("")) == 0);
  assert(compare_views(STR_VIEW("app"), STR_VIEW("apple")) == -1);
  assert(compare_views(STR_VIEW("apple"), STR_VIEW("app")) == 1);
  assert(compare_views(STR_VIEW("\x7F"), STR_VIEW("\x80")) == -1);
}

// ============================================================================
// 2. Searching, Slicing & Splitting (Read-Only)
// ============================================================================

static void test_view_find(void) {
  str_view_t nil = {NULL, 0};
  str_view_t haystack = STR_VIEW("ababa");

  str_view_t match = view_find(haystack, STR_VIEW("ba"));
  assert(match.len == 2);
  assert((match.data - haystack.data) == 1);

  assert(view_find(haystack, haystack).data == haystack.data);
  assert(view_find(haystack, STR_VIEW("ababab")).data == NULL);
  assert(view_find(haystack, STR_VIEW("")).data == NULL);
  assert(view_find(nil, STR_VIEW("a")).data == NULL);
}

static void test_view_between(void) {
  str_view_t v = view_between(STR_VIEW("Data [TARGET] end"), STR_VIEW("["), STR_VIEW("]"));
  assert(v.len == 6);
  assert(memcmp(v.data, "TARGET", 6) == 0);

  // Adjacent markers yield 0 length
  v = view_between(STR_VIEW("[]"), STR_VIEW("["), STR_VIEW("]"));
  assert(v.data != NULL);
  assert(v.len == 0);

  // Reversed or missing markers return NULL
  assert(view_between(STR_VIEW("]a["), STR_VIEW("["), STR_VIEW("]")).data == NULL);
  assert(view_between(STR_VIEW("[abc"), STR_VIEW("["), STR_VIEW("]")).data == NULL);
}

static void test_view_strip(void) {
  str_view_t nil = {NULL, 0};

  str_view_t v = view_strip(STR_VIEW(" \t\r\nClean data\v\f "));
  assert(v.len == 10);
  assert(memcmp(v.data, "Clean data", 10) == 0);

  assert(view_strip(STR_VIEW("   \t\n  ")).len == 0);
  assert(view_strip(nil).len == 0);
}

static void test_str_view_array_fill(void) {
  str_view_t arr[4];
  int count;

  // Empty input yields 0 items
  assert(view_array_fill(arr, 4, STR_VIEW(""), STR_VIEW(",")) == 0);
  assert(view_array_fill(arr, 4, (str_view_t){NULL, 0}, STR_VIEW(",")) == 0);

  // Multi-char delimiter split
  count = view_array_fill(arr, 4, STR_VIEW("user||pass||admin"), STR_VIEW("||"));
  assert(count == 3);
  assert(arr[0].len == 4);
  assert(memcmp(arr[2].data, "admin", 5) == 0);

  // Consecutive delimiters yield empty views
  count = view_array_fill(arr, 4, STR_VIEW(",,,"), STR_VIEW(","));
  assert(count == 4);
  assert(arr[0].len == 0);
  assert(arr[3].len == 0);

  // Missing delimiter yields 1 token
  count = view_array_fill(arr, 4, STR_VIEW("NoDelim"), STR_VIEW(","));
  assert(count == 1);
  assert(arr[0].len == 7);

  // Capacity overflow and NULL guards
  assert(view_array_fill(arr, 2, STR_VIEW("1,2,3"), STR_VIEW(",")) == -1);
  assert(view_array_fill(NULL, 4, STR_VIEW("a,b"), STR_VIEW(",")) == -1);
}

// ============================================================================
// 3. Buffer Append & In-Place Mutation (str_buf_t)
// ============================================================================

static void test_buf_append(void) {
  str_view_t nil = {NULL, 0};
  str_buf_t buf = STR_BUF(8);

  // Append to empty buffer
  assert(buf_append(&buf, STR_VIEW("abc")));
  assert(buf.len == 3);
  assert(memcmp(buf.data, "abc", 3) == 0);

  // Overlapping self-append (memmove safety)
  assert(buf_append(&buf, view_from_buf(&buf)));
  assert(buf.len == 6);
  assert(memcmp(buf.data, "abcabc", 6) == 0);

  // Append up to exact 8-byte capacity (6 + 2 = 8 bytes)
  assert(buf_append(&buf, STR_VIEW("de")));
  assert(buf.len == 8);
  assert(memcmp(buf.data, "abcabcde", 8) == 0);

  // Overflow fails and preserves existing content & length
  assert(!buf_append(&buf, STR_VIEW("f")));
  assert(buf.len == 8);
  assert(memcmp(buf.data, "abcabcde", 8) == 0);

  // Empty or NULL source succeeds as no-op
  str_view_t empty_between = view_between(STR_VIEW("[]"), STR_VIEW("["), STR_VIEW("]"));
  assert(buf_append(&buf, empty_between));
  assert(buf_append(&buf, STR_VIEW("")));
  assert(buf_append(&buf, nil));
  assert(buf.len == 8);

  // Invalid buffer guards
  assert(!buf_append(NULL, STR_VIEW("a")));

  str_buf_t null_data_buf = {NULL, 0, 8};
  assert(!buf_append(&null_data_buf, STR_VIEW("a")));

  str_buf_t zero_cap_buf = {buf.data, 0, 0};
  assert(!buf_append(&zero_cap_buf, STR_VIEW("a")));
}

static void test_buf_case_conversion(void) {
  str_buf_t buf = STR_BUF(8);

  buf_to_upper(NULL);
  buf_to_lower(NULL);

  // Processes exact buf.len regardless of embedded '\0'
  assert(buf_append(&buf, STR_VIEW("a\xFFz!\0b")));
  buf_to_upper(&buf);
  assert(memcmp(buf.data, "A\xFFZ!\0B", buf.len) == 0);

  buf_to_lower(&buf);
  assert(memcmp(buf.data, "a\xFFz!\0b", buf.len) == 0);
}

// ============================================================================
// Entry Point
// ============================================================================

int main(void) {
  test_demo();
  test_view_creation();
  test_compare_view();
  test_view_find();
  test_view_between();
  test_view_strip();
  test_str_view_array_fill();
  test_buf_append();
  test_buf_case_conversion();

  printf("All tests passed!\n");
  return 0;
}
