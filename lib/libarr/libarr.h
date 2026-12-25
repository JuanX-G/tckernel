#ifndef LIBARR_H_
#define LIBARR_H_

#include <stddef.h>

#define define_arr(T) \
	ARR___DEFINE_ARR_NAMED(T, Arr##T)

#define ARR___DEFINE_ARR_NAMED(T, Name)                      \
	typedef struct {                                         \
		T* data;                                             \
		size_t len;                                          \
		size_t cap;                                          \
	} Name;                                                  \
                                                             \
	inline int Name##_push(Name* v, T value) {               \
		if (v->len == v->cap) {                              \
			size_t new_cap = (v->cap == 0) ? 8 : v->cap * 2; \
			T* tmp = realloc(v->data, new_cap * sizeof(T));  \
			if (!tmp) {                                      \
				return 1;                                    \
			}                                                \
			v->data = tmp;                                   \
			v->cap = new_cap;                                \
		}                                                    \
		v->data[v->len++] = value;                           \
		return 0;                                            \
	}                                                        \
                                                             \
	inline T Name##_pop(Name* v) {                           \
		return v->data[--v->len];                            \
	}                                                        \
                                                             \
	inline void Name##_free(Name* v) {                       \
		free(v->data);                                       \
		v->data = nullptr;                                   \
		v->len = 0;                                          \
		v->cap = 0;                                          \
	}

#endif
