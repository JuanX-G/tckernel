#ifndef I_LIBQUE_H_
#define I_LIBQUE_H_

#include <stdalign.h>
#include <stdbit.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define DEFINE_STATIC_QUEUE(Name, T, CAP)                               \
    static_assert(((CAP) & ((CAP) - 1)) == 0 && (CAP) > 0,              \
		  "CAP must be a power of 2");                          \
    typedef struct {                                                    \
	alignas(64) size_t head;                                        \
	alignas(64) size_t tail;                                        \
	alignas(64) T buf[CAP];                                         \
    } Name;                                                             \
                                                                        \
    static inline void Name##_init(Name* q) {                           \
	q->head = 0;                                                    \
	q->tail = 0;                                                    \
    }                                                                   \
                                                                        \
    static inline size_t Name##_len(const Name* q) {                    \
	return q->tail - q->head;                                       \
    }                                                                   \
                                                                        \
    static inline bool Name##_is_empty(const Name* q) {                 \
	return q->head == q->tail;                                      \
    }                                                                   \
                                                                        \
    static inline bool Name##_is_full(const Name* q) {                  \
	return (q->tail - q->head) == (CAP);                            \
    }                                                                   \
                                                                        \
    static inline bool Name##_push(Name* restrict q, T val) {           \
	size_t t = q->tail;                                             \
	if (__builtin_expect((t - q->head) == (CAP), 0)) return false;  \
	q->buf[t & ((CAP) - 1)] = val;                                  \
	q->tail = t + 1;                                                \
	return true;                                                    \
    }                                                                   \
                                                                        \
    static inline bool Name##_pop(Name* restrict q, T* restrict out) {  \
	size_t h = q->head;                                             \
	if (__builtin_expect(h == q->tail, 0)) return false;            \
	*out = q->buf[h & ((CAP) - 1)];                                 \
	q->head = h + 1;                                                \
	return true;                                                    \
    }                                                                   \
                                                                        \
    static inline void Name##_push_unchecked(Name* restrict q, T val) { \
	size_t t = q->tail;                                             \
	q->buf[t & ((CAP) - 1)] = val;                                  \
	q->tail = t + 1;                                                \
    }                                                                   \
                                                                        \
    static inline T Name##_pop_unchecked(Name* restrict q) {            \
	size_t h = q->head;                                             \
	T val = q->buf[h & ((CAP) - 1)];                                \
	q->head = h + 1;                                                \
	return val;                                                     \
    }

#define DEFINE_DYNAMIC_QUEUE(Name, T)                                               \
    typedef struct {                                                                \
	T* restrict buf;                                                            \
	size_t head;                                                                \
	size_t tail;                                                                \
	size_t mask; /* Always (capacity - 1) */                                    \
    } Name;                                                                         \
                                                                                    \
    static inline bool Name##_init(Name* q, size_t min_cap) {                       \
	size_t cap = min_cap < 8 ? 8 : stdc_bit_ceil(min_cap);                      \
	q->buf = aligned_alloc(64, cap * sizeof(T));                                \
	if (__builtin_expect(!q->buf, 0)) return false;                             \
	q->head = 0;                                                                \
	q->tail = 0;                                                                \
	q->mask = cap - 1;                                                          \
	return true;                                                                \
    }                                                                               \
    static inline void Name##_free(Name* q) {                                       \
	free(q->buf);                                                               \
	q->buf = nullptr;                                                           \
    }                                                                               \
    static inline size_t Name##_len(const Name* q) {                                \
	return q->tail - q->head;                                                   \
    }                                                                               \
    static inline bool Name##_is_empty(const Name* q) {                             \
	return q->head == q->tail;                                                  \
    }                                                                               \
    static inline bool Name##_grow(Name* restrict q) {                              \
	size_t old_cap = q->mask + 1;                                               \
	size_t new_cap = old_cap << 1;                                              \
	T* restrict new_buf = aligned_alloc(64, new_cap * sizeof(T));               \
	if (__builtin_expect(!new_buf, 0)) return false;                            \
                                                                                    \
	size_t len = q->tail - q->head;                                             \
	size_t h_idx = q->head & q->mask;                                           \
	size_t first_chunk = old_cap - h_idx;                                       \
                                                                                    \
	if (first_chunk >= len) {                                                   \
	    memcpy(new_buf, q->buf + h_idx, len * sizeof(T));                       \
	} else {                                                                    \
	    memcpy(new_buf, q->buf + h_idx, first_chunk * sizeof(T));               \
	    memcpy(new_buf + first_chunk, q->buf, (len - first_chunk) * sizeof(T)); \
	}                                                                           \
                                                                                    \
	free(q->buf);                                                               \
	q->buf = new_buf;                                                           \
	q->head = 0;                                                                \
	q->tail = len;                                                              \
	q->mask = new_cap - 1;                                                      \
	return true;                                                                \
    }                                                                               \
    static inline bool Name##_push(Name* restrict q, T val) {                       \
	size_t t = q->tail;                                                         \
	size_t m = q->mask;                                                         \
	if (__builtin_expect((t - q->head) > m, 0)) {                               \
	    if (!Name##_grow(q)) return false;                                      \
	    t = q->tail;                                                            \
	    m = q->mask;                                                            \
	}                                                                           \
	q->buf[t & m] = val;                                                        \
	q->tail = t + 1;                                                            \
	return true;                                                                \
    }                                                                               \
    static inline bool Name##_pop(Name* restrict q, T* restrict out) {              \
	size_t h = q->head;                                                         \
	if (__builtin_expect(h == q->tail, 0)) return false;                        \
	*out = q->buf[h & q->mask];                                                 \
	q->head = h + 1;                                                            \
	return true;                                                                \
    }

#endif