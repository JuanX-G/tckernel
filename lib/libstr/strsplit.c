#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "libstr.h"

static bool list_push(StringList* list, String* item) {
    if (!item) return false;
    if (list->count == list->cap) {
	size_t ncap = list->cap == 0 ? 8 : list->cap * 2;
	String** nitems = realloc(list->items, ncap * sizeof(String*));
	if (!nitems) {
	    str_free(item);
	    return false;
	}
	list->items = nitems;
	list->cap = ncap;
    }
    list->items[list->count++] = item;
    return true;
}

StringList str_split(const String* s, const char* delim) {
    StringList list = {.items = NULL, .count = 0, .cap = 0};
    if (!s || !delim) return list;

    size_t dlen = strlen(delim);
    if (dlen == 0) {
	list_push(&list, string_new_len(s->buf, s->len));
	return list;
    }

    size_t start = 0;
    while (start <= s->len) {
	long pos = str_find(s, delim, start);
	if (pos < 0) {
	    list_push(&list, string_new_len(s->buf + start, s->len - start));
	    break;
	}
	list_push(&list, string_new_len(s->buf + start, (size_t)pos - start));
	start = (size_t)pos + dlen;
    }
    return list;
}

String* str_join(const StringList* list, const char* sep) {
    if (!list) return NULL;
    String* out = string_new_len("", 0);
    if (!out || list->count == 0) return out;

    for (size_t i = 0; i < list->count; i++) {
	if (i > 0 && sep) str_append_cstr(out, sep);
	str_append(out, list->items[i]);
    }
    return out;
}
