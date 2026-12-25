#ifndef LIBDB_H_
#define LIBDB_H_
#include <libpq-fe.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "lib/libdbpool/libdbpool.h"
#include "lib/libstr/libstr.h"

typedef ExecStatusType PGExecStatusType;

typedef enum {
	DBDT_Bool = 16,
	DBDT_Char = 18,
	DBDT_Int8 = 20,
	DBDT_Int4 = 23,
	DBDT_OID = 26,
	DBDT_Text = 25,
	DBDT_Json = 114,
	DBDT_UNKNOWN = 705,
	DBDT_Varchar = 1043,
	DBDT_Date = 1082,
	DBDT_Time = 1083,
	DBDT_Timestamp = 1114,
	DBDT_Timestampzn = 1184,
} DB_DataTypes;

typedef struct {
	const String* cmd;
	int nParams;
	const String* const* vals;
} DBQuery;

typedef struct {
	String* val;
	bool null;
} DBEntry;

typedef struct {
	int nrows;
	int nfields;

	String** ColNames;
	int NamesLen;

	DB_DataTypes* ColTypes;

	size_t EntriesLen;
	DBEntry res[];
} DBResult;

int dbquery_run(PGConnHandle* h, DBQuery* q, DBResult** r,
                PGExecStatusType* exec_stat, char** err_msg);

void destroy_db_result(DBResult* r);

#endif
