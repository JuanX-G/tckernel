#ifndef SHMRB_H
#define SHMRB_H

#include <stdalign.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

/* One ring buffer slot. The bytes may be any data. */
typedef struct {
    uint8_t header[32];
    uint8_t data[96];
} SharedRBSlot;

/*The shm ring buffer representation */
typedef struct {
    alignas(64) atomic_uint_fast64_t write_idx;
    alignas(64) atomic_uint_fast64_t read_idx;
    uint64_t capacity;  // Stored in the remaining padding of read_idx's cache line
    SharedRBSlot slots[];
} SharedRB;

/* Handle for operating on the shm ring buffer*/
typedef struct {
    SharedRB* ring;
    size_t shm_size;
    const char* shm_name;
    int shm_fd;
} SharedRBHandle;

int init_shmrb(const char* shm_name, size_t capacity, SharedRBHandle* h);
int destroy_shmrb(SharedRBHandle* h, int* error_code);

#endif
