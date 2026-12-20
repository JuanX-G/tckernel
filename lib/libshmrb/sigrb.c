#define _POSIX_C_SOURCE 200809L
#include "sigrb.h"

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <unistd.h>

#include "shmrb.h"

/*	# Arguments
 *		rb - The underlying ring buffer for which the signaling
 *			 is to set up.
 *		h  - The handle to be populated with the singaling data
 *			 for rb.
 *	# Return Codes
 *		1 - epoll create error
 *		2 - epoll ctl error
 */
int init_shm_sigrb(SharedRBHandle* rb, SharedSigRBHandle* h) {
    int epfd = epoll_create1(0);
    if (epfd < 0) {
	perror("epoll_create1");
	return 1;
    }

    int evfd = eventfd(0, EFD_NONBLOCK);
    if (evfd < 0) {
	perror("eventfd");
	close(epfd);
	return 2;
    }

    struct epoll_event ev = {.events = EPOLLIN, .data.fd = evfd};
    if (epoll_ctl(epfd, EPOLL_CTL_ADD, evfd, &ev) < 0) {
	perror("epoll_ctl");
	close(evfd);
	close(epfd);
	return 2;
    }

    h->evfd = evfd;
    h->epfd = epfd;
    h->rb = rb;
    return 0;
}

/*
 *	# Return Codes
 *		1 - event fd close error
 *		2 - epoll fd close error
 *		3 - `destroy_shmrb()` error
 *	## error_code
 *		The code returned from `close()` or `destroy_shmrb()`
 */
int destroy_shm_sigrb(SharedSigRBHandle* h, int* error_code) {
    int evfd_close_stat = close(h->evfd);
    if (evfd_close_stat < 0) {
	perror("close");
	*error_code = evfd_close_stat;
	return 1;
    }

    int epfd_close_stat = close(h->epfd);
    if (evfd_close_stat < 0) {
	perror("close");
	*error_code = epfd_close_stat;
	return 2;
    }
    int shmrb_destroy_code = 0;
    int shmrb_destroy_stat = destroy_shmrb(h->rb, &shmrb_destroy_code);
    if (shmrb_destroy_stat < 0) {
	*error_code = shmrb_destroy_code;
	return 3;
    }
    return 0;
}

#define SPIN_CYCLES 2000
#define MAX_EVENTS 4

static inline void cpu_relax(void) {
#if defined(__x86_64__) || defined(__i386__)
    __builtin_ia32_pause();
#elif defined(__aarch64__)
    __asm__ __volatile__("yield" ::: "memory");
#endif
}

static int drain_ring(SharedRB* ring, SharedRBCallback cb, void* user_ctx, bool* keep_running) {
    const uint64_t mask = ring->capacity - 1;
    uint64_t r = atomic_load_explicit(&ring->read_idx, memory_order_relaxed);
    uint64_t w = atomic_load_explicit(&ring->write_idx, memory_order_acquire);
    int consumed = 0;

    while (r != w) {
	const SharedRBSlot* slot = &ring->slots[r & mask];
	*keep_running = cb(slot, user_ctx);

	r++;
	consumed++;
	atomic_store_explicit(&ring->read_idx, r, memory_order_release);

	if (!(*keep_running)) {
	    break;
	}
    }

    return consumed;
}

/*
 *	# Return Codes
 *		1 - epoll_wait error
 *		2 - eventfd read error
 */
int run_shm_sigrb_loop(SharedSigRBHandle* h, SharedRBCallback cb, void* user_ctx, int* error_code) {
    SharedRB* ring = h->rb->ring;
    struct epoll_event events[MAX_EVENTS];
    bool keep_running = true;

    while (keep_running) {
	if (drain_ring(ring, cb, user_ctx, &keep_running) > 0) {
	    continue;
	}

	/* Spin for a bit more in case another message is coming */
	bool got_work = false;
	for (int i = 0; i < SPIN_CYCLES; i++) {
	    uint64_t r = atomic_load_explicit(&ring->read_idx, memory_order_relaxed);
	    uint64_t w = atomic_load_explicit(&ring->write_idx, memory_order_acquire);
	    if (r != w) {
		got_work = true;
		break;
	    }
	    cpu_relax();
	}
	if (got_work) {
	    continue;
	}

	int nfds = epoll_wait(h->epfd, events, MAX_EVENTS, -1);
	if (nfds < 0) {
	    if (errno == EINTR) {
		continue;
	    }
	    perror("epoll_wait");
	    if (error_code) *error_code = errno;
	    return 1;
	}

	for (int i = 0; i < nfds; i++) {
	    if (events[i].data.fd == h->evfd) {
		uint64_t counter;
		ssize_t s = read(h->evfd, &counter, sizeof(counter));
		if (s < 0 && errno != EAGAIN) {
		    perror("read(eventfd)");
		    if (error_code) *error_code = errno;
		    return 2;
		}
	    }
	}
    }

    return 0;
}

/* # Arguments
 *	h - The handle for which the exports should be generated.
 * # Return Value
 *	The exports structure. See sigrb.h.
 */
SharedSigRBExports get_sig_shmrb_exports(SharedSigRBHandle* h) {
    SharedSigRBExports retv = {.evfd = h->evfd, .shm_fd = h->rb->shm_fd, .shm_size = h->rb->ring->capacity};
    return retv;
}