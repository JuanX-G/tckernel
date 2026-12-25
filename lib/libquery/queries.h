#ifndef QUERIES_H_
#define QUERIES_H_

#include <stddef.h>
#include <stdint.h>

#include "lib/libbread/tracking_arena.h"
#include "lib/libdbpool/libdbpool.h"

typedef struct {
	const char* instrument;
	const char* side;
	int64_t total_units;
	int64_t total_exposure;
} OpenPosition;

typedef struct {
	OpenPosition* items;
	size_t count;
} OpenPositions;

typedef struct {
	int64_t holder_id;
	const char* instrument;
	const char* side;
	int64_t units;
	int64_t price;
	const char* settlement_date;
} NewContractParams;

int q_get_balance(PGConnHandle* conn, TrackingArena* ta,
                  int64_t user_id, int64_t* out_balance, char** out_err);

int q_get_open_positions(PGConnHandle* conn, TrackingArena* ta,
                         int64_t holder_id, OpenPositions* out, char** out_err);

int q_new_contract(PGConnHandle* conn, TrackingArena* ta,
                   const NewContractParams* p, char** out_err);

int q_reissue_contract(PGConnHandle* conn, TrackingArena* ta,
                       const char* contract_code_uuid, int64_t new_holder_id, char** out_err);

int q_cancel_contract(PGConnHandle* conn, TrackingArena* ta,
                      int64_t contract_id, char** out_err);

int q_settle_contract(PGConnHandle* conn, TrackingArena* ta,
                      int64_t contract_id, int64_t settlement_pnl, char** out_err);

#endif
