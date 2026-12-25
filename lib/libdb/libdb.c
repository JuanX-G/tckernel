#include "libdb.h"

#include <libpq-fe.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dbresult.h"
#include "lib/libdbpool/libdbpool.h"
#include "lib/libstr/libstr.h"

int dbquery_run(PGConnHandle* h, DBQuery* q, DBResult** r,
                PGExecStatusType* exec_stat, char** err_msg) {
	const char* bufs[q->nParams > 0 ? q->nParams : 1];
	for (int i = 0; i < q->nParams; i++) {
		bufs[i] = q->vals[i]->buf;
	}
	h->uses++;

	PGresult* pgr =
	    PQexecParams(h->conn, q->cmd->buf, q->nParams, NULL, (q->nParams > 0 ? bufs : NULL), NULL, NULL, 0);
	ExecStatusType stat = PQresultStatus(pgr);
	if (stat == PGRES_COMMAND_OK) {
		PQclear(pgr);
		return 0;
	}

	if (stat != PGRES_TUPLES_OK) {
		char* msg_buf = PQresStatus(stat);
		size_t msg_len = strlen(msg_buf);
		char* msgcp_buf = malloc(sizeof(char) * msg_len + 1); /* @FREE */
		if (!msgcp_buf) {
			PQclear(pgr);
			*exec_stat = stat;
			return 1;
		}

		strncpy(msgcp_buf, msg_buf, msg_len + 1);
		*err_msg = msgcp_buf;

		if (stat != PGRES_NONFATAL_ERROR) {
			PQclear(pgr);
			*exec_stat = stat;
			return 2;
		}
	}

	DBResult* res = map_pgres_to_dbres(pgr); /* @FREE */
	if (!res) {
		PQclear(pgr);
		return 3;
	}

	PQclear(pgr);
	*r = res;
	return 0;
}
