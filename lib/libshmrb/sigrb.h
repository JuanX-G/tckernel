#ifndef SIGRB_H_
#define SIGRB_H_

#include "shmrb.h"

typedef struct {
    SharedRBHandle* rb;
    int evfd; /* eventfd file descriptor number */
    int epfd; /* epoll file descriptor number */
} SharedSigRBHandle;

typedef struct {
    int evfd;   /* eventfd file descriptor */
    int shm_fd; /* rb shared memory file descriptor */
    int shm_size;
} SharedSigRBExports;

/* Callback invoked for each consumed slot. Return false to stop the event loop.
 */
typedef bool (*SharedRBCallback)(const SharedRBSlot* slot, void* user_ctx);

int init_shm_sigrb(SharedRBHandle* rb, SharedSigRBHandle* h);
int run_shm_sigrb_loop(SharedSigRBHandle* h, SharedRBCallback cb,
		       void* user_ctx, int* error_code);
int destroy_shm_sigrb(SharedSigRBHandle* h, int* error_code);
SharedSigRBExports get_sig_shmrb_exports(SharedSigRBHandle* h);

#endif
