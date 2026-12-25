#ifndef TRACKING_ARENA_H_
#define TRACKING_ARENA_H_

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "arena.h"
#include "lib/libarr/libarr.h"

typedef void* AnyPtr;
typedef void (*TA___CleanupFunctionPtr)(void*);

#define DECLARE_CLEANUP_ENTRY(T, f)                                                               \
	static void TA___AUTO_CLEANUP_FUNC##T(void* e) {                                              \
		T* et = (T*)e;                                                                            \
		f(et);                                                                                    \
	}                                                                                             \
	static CleanupEntry TA___MK_CLEANUP_ENTRY##T(T* e) {                                          \
		CleanupEntry ent = (CleanupEntry){ .fptr = TA___AUTO_CLEANUP_FUNC##T, .eptr = (void*)e }; \
		return ent;                                                                               \
	}

#define APPEND_CLEANUP_ENTRY(ta, T, A) \
	ArrCleanupEntry##_push(&ta->clent, TA___MK_CLEANUP_ENTRY##T(A))

typedef struct {
	void* eptr;
	TA___CleanupFunctionPtr fptr;
} CleanupEntry;

define_arr(AnyPtr);
define_arr(CleanupEntry);

typedef struct {
	Arena ar;
	ArrAnyPtr ptrs;
	ArrCleanupEntry clent;
} TrackingArena;

#endif
