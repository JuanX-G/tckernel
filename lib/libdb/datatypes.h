#ifndef LIBDB_DT_H_
#define LIBDB_DT_H_

#include <libpq-fe.h>
#include <stdint.h>
#include <stdlib.h>

#include "libdb.h"

DB_DataTypes map_data_type(Oid oid);
DB_DataTypes get_db_col_type(PGresult* pgr, size_t col_idx);

#endif
