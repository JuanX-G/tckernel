#include "datatypes.h"

#include <libpq-fe.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "libdb.h"

DB_DataTypes map_data_type(Oid oid) {
	uint32_t id = (uint32_t)oid;
	switch (id) {  // fix dis
		case DBDT_Bool:
			return DBDT_Bool;
		case DBDT_Char:
			return DBDT_Char;
		case DBDT_Int4:
			return DBDT_Int4;
		case DBDT_Int8:
			return DBDT_Int8;
		case DBDT_Text:
			return DBDT_Text;
		default:
			return DBDT_UNKNOWN;
	}
}

DB_DataTypes get_db_col_type(PGresult* pgr, size_t col_idx) {
	Oid oid = PQftype(pgr, col_idx);
	return map_data_type(oid);
}
