#include "dbresult.h"

#include <libpq-fe.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "datatypes.h"
#include "entry.h"
#include "lib/libdb/libdb.h"
#include "lib/libstr/libstr.h"

/* TODO: Add status codes */
DBResult* map_pgres_to_dbres(PGresult* pgr) {
	int nrows = PQntuples(pgr);
	int nfields = PQnfields(pgr);

	size_t entries_len = nrows * nfields;
	size_t n = sizeof(DBResult) + (entries_len * sizeof(DBEntry));

	DBResult* res = calloc(n, 1); /* @FREE */
	if (!res)
		return NULL;
	memcpy(res, &(DBResult const){ .nrows = nrows, .nfields = nfields },
	       sizeof(DBResult));

	String** col_names = malloc(sizeof(String*) * nfields); /* @FREE */
	int names_len = 0;

	DB_DataTypes* col_types = malloc(sizeof(DB_DataTypes) * nfields); /* @FREE */
	bool types_done = false;

	size_t entries_done = 0;
	for (int i = 0; i < nrows; i++) {
		for (int j = 0; j < nfields; j++) {
			if (types_done == false) {
				char* colnm_buf = PQfname(pgr, j);
				if (colnm_buf == NULL) {
					types_done = true;
					break;
				}

				size_t name_len = strlen(colnm_buf);
				char* colnm_bufcp = malloc(name_len * sizeof(char)); /* @.FREE */
				if (!colnm_bufcp)
					goto dealloc_names;

				strncpy(colnm_bufcp, colnm_buf, name_len + 1);
				String* strpt = string_new_len(colnm_bufcp, name_len); /* @FREE */
				col_names[j] = strpt;

				DB_DataTypes tp = get_db_col_type(pgr, i);
				col_types[j] = tp;
				names_len++;
			}
			int idx = i * nfields + j;

			int create_ent_stat = create_db_entry(pgr, &res->res[idx], i, j);
			if (create_ent_stat != 0) {
				if (create_ent_stat == 2) {
					goto dealloc_entries;
				}
				// ? TODO: Maybe handle
			}
			entries_done++;
		}
		if (types_done != true)
			types_done = true;
	}

	res->EntriesLen = entries_len;
	res->nrows = nrows;
	res->nfields = nfields;
	res->NamesLen = names_len;

	res->ColNames = col_names;
	res->ColTypes = col_types;

	return res;

dealloc_entries:
	for (size_t i = 0; i < entries_done; i++)
		destroy_db_entry(&res->res[i]);
dealloc_names:
	free(res);
	for (int i = 0; i < names_len; i++) {
		str_free(col_names[i]);
	}
	free(col_names);
	free(col_types);

	return NULL;
}

void destroy_db_result(DBResult* r) {
	if (!r) return;
	for (size_t i = 0; i < r->EntriesLen; i++) {
		destroy_db_entry(&r->res[i]);
	}
	for (int i = 0; i < r->NamesLen; i++) {
		if (r->ColNames[i]) str_free(r->ColNames[i]);
	}
	free(r->ColNames);
	free(r->ColTypes);
	free(r);
}
