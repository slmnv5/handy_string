#include "handy_string.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_str_view_creation(void) {
  const char raw[] = {'A', 'B', 'C', 'D'};

  str_view_t v = STR_VIEW("Hello");
  assert(v.len == 5);
  assert(memcmp(v.data, "Hello", 5) == 0);

  assert(str_view(raw, 4).len == 4);
  assert(str_view("a\0b", 3).len == 1);
  assert(str_view("abc", 0).len == 0);

  v = str_view(NULL, 100);
  assert(v.data == NULL);
  assert(v.len == 0);
}

static void test_compare_str_view(void) {
  str_view_t nil = {NULL, 0};

  assert(compare_str_view(STR_VIEW("app"), str_view("app", 5)) == 0);
  assert(compare_str_view(nil, STR_VIEW("")) == 0);
  assert(compare_str_view(STR_VIEW("app"), STR_VIEW("apple")) == -1);
  assert(compare_str_view(STR_VIEW("\x7F"), STR_VIEW("\x80")) == -1);
}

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

static void test_str_buf_copy_and_view(void) {
  str_view_t nil = {NULL, 0};
  str_buf_t buf = STR_BUF(8);

  // Exact capacity fit (7 chars + NUL)
  assert(str_buf_copy(&buf, STR_VIEW("1234567")));
  assert(buf.len == 7);
  assert(buf.data[7] == '\0');

  // View matches buffer
  str_view_t view = str_buf_as_view(&buf);
  assert(view.data == buf.data);
  assert(view.len == 7);

  // Overlapping self-slice
  str_view_t slice = {buf.data + 4, 3};
  assert(str_buf_copy(&buf, slice));
  assert(strcmp(buf.data, "567") == 0);

  // Overflow resets buffer
  assert(!str_buf_copy(&buf, STR_VIEW("12345678")));
  assert(buf.len == 0);
  assert(buf.data[0] == '\0');

  // NULL/empty resets to ""
  str_buf_copy(&buf, STR_VIEW("abc"));
  assert(str_buf_copy(&buf, nil));
  assert(buf.len == 0);
  assert(buf.data[0] == '\0');

  // Zero-capacity guard
  str_buf_t zero_buf = {buf.data, 0, 0};
  assert(!str_buf_copy(&zero_buf, STR_VIEW("a")));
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

static void test_str_buf_to_upper(void) {
  str_buf_t buf = STR_BUF(8);

  str_buf_to_upper(NULL);

  str_buf_copy(&buf, STR_VIEW("a\xFFz!"));
  str_buf_to_upper(&buf);
  assert(memcmp(buf.data, "A\xFFZ!", 4) == 0);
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


static void test_str_buf_append(void) {
  str_view_t nil = {NULL, 0};
  str_buf_t buf = STR_BUF(8); // max 7 chars + NUL

  // Append to empty buffer
  str_buf_copy(&buf, nil);
  assert(str_buf_append(&buf, STR_VIEW("abc")));
  assert(buf.len == 3);
  assert(strcmp(buf.data, "abc") == 0);

  // Append up to exact capacity (3 + 4 = 7 chars)
  assert(str_buf_append(&buf, STR_VIEW("defg")));
  assert(buf.len == 7);
  assert(strcmp(buf.data, "abcdefg") == 0);
  assert(buf.data[7] == '\0');

  // Overflow fails and preserves existing content
  assert(!str_buf_append(&buf, STR_VIEW("h")));
  assert(buf.len == 7);
  assert(strcmp(buf.data, "abcdefg") == 0);

  // Empty or NULL source returns false without modifying buffer
  assert(!str_buf_append(&buf, STR_VIEW("")));
  assert(!str_buf_append(&buf, nil));
  assert(buf.len == 7);

  // NULL destination and zero-capacity guards
  assert(!str_buf_append(NULL, STR_VIEW("a")));

  str_buf_t null_data_buf = {NULL, 0, 8};
  assert(!str_buf_append(&null_data_buf, STR_VIEW("a")));

  str_buf_t zero_cap_buf = {buf.data, 0, 0};
  assert(!str_buf_append(&zero_cap_buf, STR_VIEW("a")));
}

int main(void) {
  test_str_view_creation();
  test_compare_str_view();
  test_str_view_find();
  test_str_buf_copy_and_view();
  test_str_view_between();
  test_str_buf_append();
  test_str_buf_to_upper();
  test_str_view_strip();
  test_str_view_array_fill();
 
  printf("All tests passed!\n");
  return 0;
}
