#define _POSIX_C_SOURCE 200809L
#include <libpq-fe.h>
#include <stdbool.h>

#include "libdbpool.h"

bool is_pgconn_expired(PGConnHandle* h);
int roll_pgconn(PGConnHandle* h, char* connstr);
