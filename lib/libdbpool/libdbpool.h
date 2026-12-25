#ifndef LIBDBPOOL_H_
#define LIBDBPOOL_H_
#include <libpq-fe.h>
#include <pthread.h>
#include <stdbool.h>
#include <time.h>

#include "lib/libstr/libstr.h"
#include "lib/libwork/libwork.h"

#define PGCONNPOOL_SZ 32
#define PGCONN_SWEEP_INTERVAL_SEC 45

/* The maximum life time of a pg connection. Given in seconds. */
#define PGCONN_MAX_LIFETIME 600
#define PGCONN_MAX_USES 70

typedef struct {
	int uses;
	time_t created_at;
	PGconn* conn;
	bool orphaned;
} PGConnHandle;

typedef struct {
	PGConnHandle* conns[PGCONNPOOL_SZ];
	bool in_use[PGCONNPOOL_SZ];
	bool dead[PGCONNPOOL_SZ];  // connections to reestablish.
	pthread_mutex_t mtx;
	pthread_cond_t freed;
	char* connstr;
	bool destroyed;
	WorkerHandle worker;
} PGConnPool;

int init_pgconn_pool(String* connstr, PGConnPool* pool);
int destroy_pgconn_pool(PGConnPool* pool);
int init_pgconn_handle(char* connstr, PGConnHandle* h);
int destroy_pgconn_handle(PGConnHandle* h);

int pgdbpool_get_handle(PGConnPool* p, PGConnHandle** h);
int pgdbpool_ret_handle(PGConnPool* p, PGConnHandle* h);
void pool_background_worker(void* arg);

#endif
