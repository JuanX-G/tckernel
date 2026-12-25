#ifndef ARENA_H_
#define ARENA_H_
#include <stddef.h>
#include <stdint.h>

#include "lib/libarr/libarr.h"

typedef struct {
	uint8_t* buf;
	size_t idx;
	size_t cap;
} Arena;

Arena init_arena(uint8_t* buf, size_t cap);
void* arena_alloc(Arena* a, size_t size, size_t align);
void arena_reset(Arena* a);

#define arena_push(arena, type) \
	((type*)arena_alloc((arena), sizeof(type), alignof(type)))

#endif
