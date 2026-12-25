// lib/sql/sql_queries.h
#ifndef SQL_QUERIES_H_
#define SQL_QUERIES_H_

#include "lib/libstr/libstr.h"

static const char SQL_GET_BALANCE_RAW[] = {
#embed "../include/get_balance.sql"
	, '\0'
};
static const char SQL_GET_OPEN_RAW[] = {
#embed "../include/get_open.sql"
	, '\0'
};
static const char SQL_NEW_CONTRACT_RAW[] = {
#embed "../include/new_contract.sql"
	, '\0'
};
static const char SQL_REISSUED_RAW[] = {
#embed "../include/reissued.sql"
	, '\0'
};
static const char SQL_CANCELLED_RAW[] = {
#embed "../include/cancelled.sql"
	, '\0'
};
static const char SQL_SETTLED_RAW[] = {
#embed "../include/settled.sql"
	, '\0'
};

#define SQL_STR(raw) ((String){ .buf = (char*)(raw), .len = sizeof(raw) - 1, .cap = sizeof(raw) - 1 })

static const String SQL_GET_BALANCE = SQL_STR(SQL_GET_BALANCE_RAW);
static const String SQL_GET_OPEN = SQL_STR(SQL_GET_OPEN_RAW);
static const String SQL_NEW_CONTRACT = SQL_STR(SQL_NEW_CONTRACT_RAW);
static const String SQL_REISSUED = SQL_STR(SQL_REISSUED_RAW);
static const String SQL_CANCELLED = SQL_STR(SQL_CANCELLED_RAW);
static const String SQL_SETTLED = SQL_STR(SQL_SETTLED_RAW);

#endif
