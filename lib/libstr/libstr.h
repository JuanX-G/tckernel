#ifndef LIBSTR_H_
#define LIBSTR_H_
#include <stddef.h>
#include <stdint.h>

typedef struct {
    char* buf;
    size_t len;
    size_t cap;
} String;

typedef struct {
    String** items;
    size_t count;
    size_t cap;
} StringList;

String* string_new(const char* s);
String* string_new_len(const char* s, size_t len);
void str_free(String* s);
void str_list_free(StringList* list);

bool str_append(String* dst, const String* src);
bool str_append_cstr(String* dst, const char* src);
String* str_slice(const String* s, size_t start, size_t end);
uint64_t str_find(const String* s, const char* needle, size_t start_pos);
bool cat_string(String* s1, const String* s2);
bool str_starts_with(const String* s, const char* prefix);
bool str_ends_with(const String* s, const char* suffix);
void str_trim(String* s);
StringList str_split(const String* s, const char* delim);
String* str_join(const StringList* list, const char* sep);

#endif
