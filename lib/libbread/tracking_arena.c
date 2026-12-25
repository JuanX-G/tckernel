#include "tracking_arena.h"

#include <stddef.h>

void destroy_tracking_arena(TrackingArena* ta) {
	for (size_t i = ta->clent.len; i-- > 0;) {
		CleanupEntry e = ta->clent.data[i];
		if (e.fptr && e.eptr)
			e.fptr(e.eptr);
	}
	ArrCleanupEntry_free(&ta->clent);

	for (size_t i = ta->ptrs.len; i-- > 0;) {
		free(ta->ptrs.data[i]);
	}
	ArrAnyPtr_free(&ta->ptrs);
}
