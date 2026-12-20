#ifndef LIBDB_ENT_H_
#define LIBDB_ENT_H_

#include <libpq-fe.h>

#include "libdb.h"

int create_db_entry(PGresult* pgr, DBEntry* e, size_t row_idx, size_t col_idx);
void destroy_db_entry(DBEntry* e);

#endif
