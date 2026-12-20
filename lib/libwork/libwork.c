#define _POSIX_C_SOURCE 200809L
#include "libwork.h"

#include <errno.h>
#include <time.h>

static void* worker_loop(void* arg) {
    WorkerHandle* w = (WorkerHandle*)arg;

    pthread_mutex_lock(&w->lock);
    while (!w->stop_requested) {
	struct timespec ts;
	clock_gettime(CLOCK_REALTIME, &ts);
	ts.tv_sec += w->interval_sec;

	while (!w->stop_requested) {
	    int rc = pthread_cond_timedwait(&w->cond, &w->lock, &ts);
	    if (rc == ETIMEDOUT) {
		break;
	    }
	}

	if (w->stop_requested) {
	    break;
	}

	pthread_mutex_unlock(&w->lock);
	w->task(w->ctx);
	pthread_mutex_lock(&w->lock);
    }
    pthread_mutex_unlock(&w->lock);

    return NULL;
}

int bg_worker_start(WorkerHandle* w, bg_task_fn task, void* ctx,
		    int interval_sec) {
    w->task = task;
    w->ctx = ctx;
    w->interval_sec = interval_sec;
    w->stop_requested = false;
    w->running = false;

    if (pthread_mutex_init(&w->lock, NULL) != 0)
	return -1;
    if (pthread_cond_init(&w->cond, NULL) != 0) {
	pthread_mutex_destroy(&w->lock);
	return -1;
    }

    if (pthread_create(&w->thread, NULL, worker_loop, w) != 0) {
	pthread_cond_destroy(&w->cond);
	pthread_mutex_destroy(&w->lock);
	return -1;
    }

    w->running = true;
    return 0;
}

void bg_worker_stop(WorkerHandle* w) {
    if (!w->running)
	return;

    pthread_mutex_lock(&w->lock);
    w->stop_requested = true;
    pthread_cond_signal(&w->cond);
    pthread_mutex_unlock(&w->lock);

    pthread_join(w->thread, NULL);

    pthread_cond_destroy(&w->cond);
    pthread_mutex_destroy(&w->lock);
    w->running = false;
}
