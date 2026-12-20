#include <libpq-fe.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dbresult.h"
#include "lib/libstr/libstr.h"

int create_db_entry(PGresult* pgr, DBEntry* e, size_t row_idx, size_t col_idx) {
    char* val_buf = PQgetvalue(pgr, row_idx, col_idx);
    if (!val_buf) {
	return 1;
    }

    bool null = (PQgetisnull(pgr, row_idx, col_idx) == 1) ? true : false;
    e->null = null;

    if (null == true) {
	return 0;
    }

    String* str = string_new(val_buf); /* @FREE */
    if (!str)
	return 2;

    e->val = str;
    return 0;
}

void destroy_db_entry(DBEntry* e) {
    if (e->null == false && e->val) {
	str_free(e->val);
    }
    return;
}
