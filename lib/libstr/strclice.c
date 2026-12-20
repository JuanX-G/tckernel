#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "libstr.h"

String* str_slice(const String* s, size_t start, size_t end) {
    if (!s) return NULL;
    if (start > s->len) start = s->len;
    if (end > s->len) end = s->len;
    if (start >= end) return string_new_len("", 0);

    return string_new_len(s->buf + start, end - start);
}

uint64_t str_find(const String* s, const char* needle, size_t start_pos) {
    if (!s || !needle || start_pos > s->len) return -1;
    size_t nlen = strlen(needle);
    if (nlen == 0) return (long)start_pos;
    if (nlen > s->len - start_pos) return -1;

    const char* end = s->buf + s->len - nlen;
    for (const char* p = s->buf + start_pos; p <= end; p++) {
	if (memcmp(p, needle, nlen) == 0) {
	    return (long)(p - s->buf);
	}
    }
    return -1;
}

bool str_starts_with(const String* s, const char* prefix) {
    if (!s || !prefix) return false;
    size_t plen = strlen(prefix);
    if (plen > s->len) return false;
    return memcmp(s->buf, prefix, plen) == 0;
}

bool str_ends_with(const String* s, const char* suffix) {
    if (!s || !suffix) return false;
    size_t slen = strlen(suffix);
    if (slen > s->len) return false;
    return memcmp(s->buf + (s->len - slen), suffix, slen) == 0;
}