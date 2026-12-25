#define _POSIX_C_SOURCE 200809L
#include "libdbpool.h"

#include <errno.h>
#include <libpq-fe.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "lib/libstr/libstr.h"

/* In nanoseconds (ns); for nanosleep. Equal to 100ms. */
#define FREED_COND_WAIT_TIME 100000000
#define FREED_COND_RETRY_COUNT 3

int init_pgconn_pool(String* connstr, PGConnPool* pool) {
	char* rawconnstr = connstr->buf;

	pthread_mutex_init(&pool->mtx, NULL);
	pthread_cond_init(&pool->freed, NULL);
	int final_i = 0;
	bool failed = false;

	for (int i = 0; i < PGCONNPOOL_SZ; i++) {
		PGConnHandle* conn = malloc(sizeof(PGConnHandle));
		if (!conn) {
			final_i = i;
			failed = true;
			break;
		}
		int ok = init_pgconn_handle(rawconnstr, conn);
		if (ok != 0) {
			final_i = i;
			failed = true;
			break;
		}
		pool->conns[i] = conn;
	}

	if (failed == true) {
		for (int i = 0; i < final_i; i++) {
			PGConnHandle* conn = pool->conns[i];
			destroy_pgconn_handle(conn);
			free(conn);
		}
		pthread_mutex_destroy(&pool->mtx);
		pthread_cond_destroy(&pool->freed);
		return 1;
	}

	char* connsstr_ptr = malloc(sizeof(char) * connstr->len);
	pool->connstr = connsstr_ptr;
	strncpy(pool->connstr, rawconnstr, connstr->len);

	if (bg_worker_start(&pool->worker, pool_background_worker, pool,
	                    PGCONN_SWEEP_INTERVAL_SEC) != 0) {
		for (int i = 0; i < PGCONNPOOL_SZ; i++) {
			destroy_pgconn_handle(pool->conns[i]);
			free(pool->conns[i]);
		}
		pthread_mutex_destroy(&pool->mtx);
		pthread_cond_destroy(&pool->freed);
		free(pool->connstr);
		return 1;
	}
	return 0;
}

int destroy_pgconn_pool(PGConnPool* pool) {
	bg_worker_stop(&pool->worker);
	pthread_mutex_lock(&pool->mtx);

	int in_use_list[PGCONNPOOL_SZ] = { 0 };
	size_t in_usel_idx = 0;

	for (int i = 0; i < PGCONNPOOL_SZ; i++) {
		if (pool->in_use[i] == true) {
			in_use_list[in_usel_idx] = i;
			in_usel_idx++;
			continue;
		}
		PGConnHandle* conn = pool->conns[i];
		destroy_pgconn_handle(conn);
		free(conn);
	}

	for (size_t i = 0; i < in_usel_idx; i++) {
		int j = in_use_list[i];
		if (pool->in_use[j] == true) {
			pool->conns[j]->orphaned = true;
			continue;
		}
		PGConnHandle* conn = pool->conns[i];
		destroy_pgconn_handle(conn);
		free(conn);
	}

	pool->destroyed = true;
	struct timespec ts = { .tv_nsec = 3 * FREED_COND_WAIT_TIME, .tv_sec = 0 };
	nanosleep(&ts, NULL);

	bool cond_freed = false;

	for (int i = 0; i < FREED_COND_RETRY_COUNT; i++) {
		int ok = pthread_cond_destroy(&pool->freed);
		if (ok != EBUSY) {
			cond_freed = true;
			break;
		}

		struct timespec ts = { .tv_nsec = FREED_COND_WAIT_TIME, .tv_sec = 0 };
		nanosleep(&ts, NULL);
	}

	free(pool->connstr);

	pthread_mutex_unlock(&pool->mtx);
	pthread_mutex_destroy(&pool->mtx);
	if (cond_freed != true)
		return 1;
	return 0;
}

int init_pgconn_handle(char* connstr, PGConnHandle* h) {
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
	h->orphaned = false;
	return 0;
}

int destroy_pgconn_handle(PGConnHandle* h) {
	if (!h->conn) {
		return 1;
	}
	PQfinish(h->conn);
	return 0;
}
