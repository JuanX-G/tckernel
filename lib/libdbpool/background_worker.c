#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "common.h"
#include "lib/libjitter/libjitter.h"
#include "libdbpool.h"

void pool_background_worker(void* arg) {
    PGConnPool* pool = (PGConnPool*)arg;
    int stat_mtx_lock = pthread_mutex_lock(pool->mtx);
    if (stat_mtx_lock != 0) {
	return;
    }
    uint64_t seed = xors_rand_gen((uint8_t)arg);

    for (size_t i = 0; i < PGCONNPOOL_SZ; i++) {
	if (pool->in_use[i] == true)
	    continue;

	PGConnHandle* conn = pool->conns[i];
	if (pool->dead[i] == true) {
	    pthread_mutex_unlock(pool->mtx);
	    uint64_t jitter = xors_rand(&seed);
	    uint64_t wait_tm = jitter_range(jitter, 20, 81);
	    struct timespec tms = {.tv_nsec = wait_tm * 100};
	    nanosleep(&tms, NULL);

	    int ok = roll_pgconn(conn, pool->connstr);
	    if (ok == 0) {
		pool->dead[i] = false;
	    }
	    pthread_mutex_lock(pool->mtx);
	    continue;
	}

	if (is_pgconn_expired(conn) == true) {
	    pool->in_use[i] = true;

	    pthread_mutex_unlock(pool->mtx);
	    destroy_pgconn_handle(conn);

	    int ok = roll_pgconn(conn, pool->connstr);
	    if (ok != 0) {
		pool->dead[i] = true;
	    }
	    pthread_mutex_lock(pool->mtx);
	    pool->in_use[i] = false;
	}
    }
    pthread_mutex_unlock(pool->mtx);

    return;
}
