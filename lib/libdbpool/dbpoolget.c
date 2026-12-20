#define _POSIX_C_SOURCE 200809L
#include <libpq-fe.h>
#include <pthread.h>
#include <stdbool.h>

#include "common.h"
#include "libdbpool.h"

int pgdbpool_get_handle(PGConnPool* p, PGConnHandle* h) {
    int ret_code = 0;
    pthread_mutex_lock(p->mtx);
    bool found = false;
    for (int i = 0; i < PGCONNPOOL_SZ; i++) {
	if (p->in_use[i] == true)
	    continue;
	if (p->dead[i] == true)
	    continue;

	PGConnHandle* conn = p->conns[i];
	if (is_pgconn_expired(conn) == true) {
	    destroy_pgconn_handle(conn);
	    int ok = roll_pgconn(conn, p->connstr);
	    if (ok != 0) {
		ret_code = 1;
		p->dead[i] = true;
		goto done;
	    }
	}
	p->in_use[i] = true;
	h = conn;
	found = true;
	break;
    }

    if (found == true)
	ret_code = 0;
    else
	ret_code = 2;

done:
    pthread_mutex_unlock(p->mtx);
    return ret_code;
}

int pgdbpool_ret_handle(PGConnPool* p, PGConnHandle* h) {
    if (p->destroyed == true)
	return 1;
    int ret_code = 0;
    pthread_mutex_lock(p->mtx);
    int free_idx = 0;
    for (int i = 0; i < PGCONNPOOL_SZ; i++) {
	if (p->in_use[i] == false)
	    continue;

	if (is_pgconn_expired(h) == true) {
	    destroy_pgconn_handle(h);
	    int ok = roll_pgconn(h, p->connstr);
	    if (ok != 0) {
		ret_code = 2;
		p->dead[i] = true;
	    }
	}
	free_idx = i;
	break;
    }

    p->in_use[free_idx] = false;
    pthread_mutex_unlock(p->mtx);

    pthread_cond_signal(p->freed);
    return ret_code;
}
