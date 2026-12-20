#include "libstr.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

String* string_new_len(const char* s, size_t len) {
    // Ensure at least 16 bytes so cap is never 0, plus room for '\0'
    size_t cap = (len + 1) * 2;
    if (cap < 16)
	cap = 16;

    String* str = malloc(sizeof(String));
    if (!str)
	return NULL;

    str->buf = malloc(cap);
    if (!str->buf) {
	free(str);
	return NULL;
    }

    if (s && len > 0) {
	memcpy(str->buf, s, len);
    }
    str->buf[len] = '\0';
    str->len = len;
    str->cap = cap;
    return str;
}

String* string_new(const char* s) {
    return string_new_len(s, s ? strlen(s) : 0);
}

void str_free(String* s) {
    if (!s)
	return;
    free(s->buf);
    free(s);
}

void str_list_free(StringList* list) {
    if (!list)
	return;
    for (size_t i = 0; i < list->count; i++) {
	str_free(list->items[i]);
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->cap = 0;
}

bool cat_string(String* s1, const String* s2) {
    if (!s1 || !s2)
	return false;

    size_t nlen = s1->len + s2->len;
    if (nlen + 1 > s1->cap) {
	size_t ncap = s1->cap * 2;
	if (ncap < nlen + 1) {
	    ncap = nlen + 1;
	}
	char* new_buf = realloc(s1->buf, ncap);
	if (!new_buf)
	    return false;

	s1->buf = new_buf;
	s1->cap = ncap;
    }

    memcpy(s1->buf + s1->len, s2->buf, s2->len);
    s1->buf[nlen] = '\0';
    s1->len = nlen;
    return true;
}
