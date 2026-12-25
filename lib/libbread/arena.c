#include "arena.h"

#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

Arena init_arena(uint8_t* buf, size_t cap) {
	Arena a = { .buf = buf, .idx = 0, cap = 0 };
	return a;
}

void* arena_alloc(Arena* a, size_t size, size_t align) {
	size_t mask = align - 1;
	size_t aligned_offset = (a->idx + mask) & ~mask;

	if (aligned_offset > a->cap || size > a->cap - aligned_offset) {
		return NULL;
	}

	void* ptr = &a->buf[aligned_offset];
	a->idx = aligned_offset + size;
	return ptr;
}

void arena_reset(Arena* a) {
	a->idx = 0;
}

typedef size_t ArenaMark;

void arena_init(Arena* a, void* backing_buf, size_t capacity) {
	a->buf = (uint8_t*)backing_buf;
	a->cap = capacity;
	a->idx = 0;
}

ArenaMark arena_mark(const Arena* a) {
	return a->idx;
}

void arena_rewind(Arena* a, ArenaMark mark) {
	if (mark <= a->idx) {
		a->idx = mark;
	}
}
