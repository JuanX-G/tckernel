#include "libquery.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lib/libdb/libdb.h"

static void destroy_owned_cstr(OwnedCStr* s) {
	free(s);
}

DECLARE_CLEANUP_ENTRY(DBResult, destroy_db_result);
DECLARE_CLEANUP_ENTRY(OwnedCStr, destroy_owned_cstr);

const String* arena_fmt_str(Arena* ar, const char* fmt, ...) {
	va_list ap, ap2;
	va_start(ap, fmt);
	va_copy(ap2, ap);

	int len = vsnprintf(NULL, 0, fmt, ap);
	va_end(ap);
	if (len < 0) {
		va_end(ap2);
		return NULL;
	}

	char* buf = arena_alloc(ar, (size_t)len + 1, alignof(char));
	String* s = arena_push(ar, String);
	if (!buf || !s) {
		va_end(ap2);
		return NULL;
	}

	vsnprintf(buf, (size_t)len + 1, fmt, ap2);
	va_end(ap2);

	s->buf = buf;
	s->len = (size_t)len;
	return s;
}

const String* arena_dup_cstr(Arena* ar, const char* src) {
	size_t len = strlen(src);
	char* buf = arena_alloc(ar, len + 1, alignof(char));
	String* s = arena_push(ar, String);
	if (!buf || !s) return NULL;

	memcpy(buf, src, len + 1);
	s->buf = buf;
	s->len = len;
	return s;
}

int exec_tracked_query(PGConnHandle* conn,
                       TrackingArena* ta,
                       const String* sql,
                       int nparams,
                       const String* const* params,
                       DBResult** out_res,
                       char** out_err) {
	DBQuery q = {
		.cmd = sql,
		.nParams = nparams,
		.vals = params,
	};

	DBResult* res = NULL;
	char* err_msg = NULL;
	PGExecStatusType stat = PGRES_EMPTY_QUERY;

	int rc = dbquery_run(conn, &q, &res, &stat, &err_msg);

	if (res) {
		APPEND_CLEANUP_ENTRY(ta, DBResult, res);
	}
	if (err_msg) {
		APPEND_CLEANUP_ENTRY(ta, OwnedCStr, err_msg);
	}

	if (out_res) *out_res = res;
	if (out_err) *out_err = err_msg;
	return rc;
}
