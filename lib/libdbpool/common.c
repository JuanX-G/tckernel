#define _POSIX_C_SOURCE 200809L
#include <libpq-fe.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "libdbpool.h"

bool is_pgconn_expired(PGConnHandle* h) {
    time_t tm;
    time(&tm);
    double diff = difftime(tm, h->created_at);
    if ((diff > PGCONN_MAX_LIFETIME) || h->uses > PGCONN_MAX_USES) {
	return true;
    }
    return false;
}

int roll_pgconn(PGConnHandle* h, char* connstr) {
    PGconn* conn = PQconnectdb(connstr);

    if (PQstatus(conn) != CONNECTION_OK) {
	PQfinish(conn);
	return 1;
    }

    h->uses = 0;
    time_t tm;
    time(&tm);
    h->created_at = tm;
    h->conn = conn;
    return 0;
}