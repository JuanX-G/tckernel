#ifndef LIBWORK_H_
#define LIBWORK_H_
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef void (*bg_task_fn)(void* ctx);

typedef struct {
    pthread_t thread;
    pthread_mutex_t lock;
    pthread_cond_t cond;
    bool stop_requested;
    bool running;

    bg_task_fn task;
    void* ctx;
    int interval_sec;
} WorkerHandle;

int bg_worker_start(WorkerHandle* w, bg_task_fn task, void* ctx,
		    int interval_sec);

void bg_worker_stop(WorkerHandle* w);

#endif
