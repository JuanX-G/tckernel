// lib/queries/queries.c
#include "queries.h"

#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>

#include "lib/sql/c/sql_queries.h"
#include "libquery.h"

static int parse_i64(const DBEntry* e, int64_t* out) {
	if (e->null || !e->val || !e->val->buf) return -1;
	char* end = NULL;
	errno = 0;
	long long v = strtoll(e->val->buf, &end, 10);
	if (errno != 0 || end == e->val->buf || *end != '\0') return -1;
	*out = (int64_t)v;
	return 0;
}

int q_get_balance(PGConnHandle* conn, TrackingArena* ta,
                  int64_t user_id, int64_t* out_balance, char** out_err) {
	const String* params[1] = {
		arena_fmt_str(&ta->ar, "%" PRId64, user_id),
	};
	if (!params[0]) return -1;

	DBResult* res = NULL;
	int rc = exec_tracked_query(conn, ta, &SQL_GET_BALANCE, 1, params, &res, out_err);
	if (rc != 0) return rc;

	if (!res || res->nrows == 0) {
		*out_balance = 0;
		return 0;
	}
	return parse_i64(&res->res[0], out_balance);
}

int q_get_open_positions(PGConnHandle* conn, TrackingArena* ta,
                         int64_t holder_id, OpenPositions* out, char** out_err) {
	const String* params[1] = {
		arena_fmt_str(&ta->ar, "%" PRId64, holder_id),
	};
	if (!params[0]) return -1;

	DBResult* res = NULL;
	int rc = exec_tracked_query(conn, ta, &SQL_GET_OPEN, 1, params, &res, out_err);
	if (rc != 0) return rc;

	out->count = (size_t)res->nrows;
	if (res->nrows == 0) {
		out->items = NULL;
		return 0;
	}

	out->items = arena_alloc(&ta->ar, sizeof(OpenPosition) * (size_t)res->nrows,
	                         alignof(OpenPosition));
	if (!out->items) return -1;

	for (int i = 0; i < res->nrows; i++) {
		DBEntry* row = &res->res[i * res->nfields];
		const String* inst = arena_dup_cstr(&ta->ar, row[0].val->buf);
		const String* side = arena_dup_cstr(&ta->ar, row[1].val->buf);
		if (!inst || !side) return -1;

		out->items[i].instrument = inst->buf;
		out->items[i].side = side->buf;
		if (parse_i64(&row[2], &out->items[i].total_units) != 0) return -1;
		if (parse_i64(&row[3], &out->items[i].total_exposure) != 0) return -1;
	}
	return 0;
}

int q_new_contract(PGConnHandle* conn, TrackingArena* ta,
                   const NewContractParams* p, char** out_err) {
	const String* params[6] = {
		arena_fmt_str(&ta->ar, "%" PRId64, p->holder_id),
		arena_dup_cstr(&ta->ar, p->instrument),
		arena_dup_cstr(&ta->ar, p->side),
		arena_fmt_str(&ta->ar, "%" PRId64, p->units),
		arena_fmt_str(&ta->ar, "%" PRId64, p->price),
		arena_dup_cstr(&ta->ar, p->settlement_date),
	};
	for (int i = 0; i < 6; i++) {
		if (!params[i]) return -1;
	}
	return exec_tracked_query(conn, ta, &SQL_NEW_CONTRACT, 6, params, NULL, out_err);
}

int q_reissue_contract(PGConnHandle* conn, TrackingArena* ta,
                       const char* contract_code_uuid, int64_t new_holder_id, char** out_err) {
	const String* params[2] = {
		arena_dup_cstr(&ta->ar, contract_code_uuid),
		arena_fmt_str(&ta->ar, "%" PRId64, new_holder_id),
	};
	if (!params[0] || !params[1]) return -1;
	return exec_tracked_query(conn, ta, &SQL_REISSUED, 2, params, NULL, out_err);
}

int q_cancel_contract(PGConnHandle* conn, TrackingArena* ta,
                      int64_t contract_id, char** out_err) {
	const String* params[1] = {
		arena_fmt_str(&ta->ar, "%" PRId64, contract_id),
	};
	if (!params[0]) return -1;
	return exec_tracked_query(conn, ta, &SQL_CANCELLED, 1, params, NULL, out_err);
}

int q_settle_contract(PGConnHandle* conn, TrackingArena* ta,
                      int64_t contract_id, int64_t settlement_pnl, char** out_err) {
	const String* params[2] = {
		arena_fmt_str(&ta->ar, "%" PRId64, contract_id),
		arena_fmt_str(&ta->ar, "%" PRId64, settlement_pnl),
	};
	if (!params[0] || !params[1]) return -1;
	return exec_tracked_query(conn, ta, &SQL_SETTLED, 2, params, NULL, out_err);
}
