#ifndef QUERY_EXEC_H_
#define QUERY_EXEC_H_

#include <stddef.h>
#include <stdint.h>

#include "lib/libbread/tracking_arena.h"
#include "lib/libdb/libdb.h"
#include "lib/libdbpool/libdbpool.h"

typedef char OwnedCStr;

void tracking_arena_cleanup(TrackingArena* ta);

const String* arena_fmt_str(Arena* ar, const char* fmt, ...);
const String* arena_dup_cstr(Arena* ar, const char* s);

int exec_tracked_query(PGConnHandle* conn,
                       TrackingArena* ta,
                       const String* sql,
                       int nparams,
                       const String* const* params,
                       DBResult** out_res,
                       char** out_err);

#endif
