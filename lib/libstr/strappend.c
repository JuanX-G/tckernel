#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "libstr.h"

static bool str_append_len(String* dst, const char* src, size_t len) {
    if (!dst || (!src && len > 0))
	return false;
    if (len == 0)
	return true;

    if (len > SIZE_MAX - dst->len - 1)
	return false;

    size_t nlen = dst->len + len;
    if (nlen + 1 > dst->cap) {
	size_t ncap = (dst->cap > SIZE_MAX / 2) ? (nlen + 1) : (dst->cap * 2);
	if (ncap < nlen + 1) {
	    ncap = nlen + 1;
	}

	char* new_buf = realloc(dst->buf, ncap);
	if (!new_buf)
	    return false;

	dst->buf = new_buf;
	dst->cap = ncap;
    }

    memmove(dst->buf + dst->len, src, len);
    dst->buf[nlen] = '\0';
    dst->len = nlen;
    return true;
}

bool str_append(String* dst, const String* src) {
    if (!dst || !src)
	return false;
    return str_append_len(dst, src->buf, src->len);
}

bool str_append_cstr(String* dst, const char* src) {
    if (!dst || !src)
	return false;
    return str_append_len(dst, src, strlen(src));
}
