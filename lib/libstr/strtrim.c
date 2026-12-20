#include <ctype.h>
#include <stddef.h>
#include <string.h>

#include "libstr.h"

void str_trim(String* s) {
    if (!s || s->len == 0) return;

    size_t start = 0;
    while (start < s->len && isspace((unsigned char)s->buf[start])) {
	start++;
    }

    size_t end = s->len;
    while (end > start && isspace((unsigned char)s->buf[end - 1])) {
	end--;
    }

    size_t new_len = end - start;
    if (start > 0 && new_len > 0) {
	memmove(s->buf, s->buf + start, new_len);
    }
    s->buf[new_len] = '\0';
    s->len = new_len;
}
