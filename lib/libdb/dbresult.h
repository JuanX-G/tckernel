#ifndef LIBDB_RES_H_
#define LIBDB_RES_H_

#include <libpq-fe.h>

#include "libdb.h"

DBResult* map_pgres_to_dbres(PGresult* pgr);
void destroy_db_result(DBResult* r);

#endif
