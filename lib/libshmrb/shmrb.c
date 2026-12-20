#define _POSIX_C_SOURCE 200809L
#include "shmrb.h"

#include <errno.h>
#include <fcntl.h>
#include <stdalign.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

/* The implementation of the shared memory (shm) ring buffer */

/* Creates a new shm ring buffer.
 * # Arguments
 * 	shm_name - Buffer name. Depending on the environment it may have
 *			   a max length. It is recomended to keep it below 255
 *			   chars. It must be terminated with a NUL byte.
 *	capacity - Capacity for the buffer. It must be a power of 2.
 *			   If it is not a power of 2 101 is returned before
 *			   any allocations are made or FDs opened.
 *	h 		 - The handle for the buffer to be put into. The buffer
 *			   pointer and metadata are saved into the handle.
 * # Return Codes
 *		1   - shm opening error
 *		2   - File truncation error
 *		3   - mmap error
 *		101 - invalid shm_size, not a power of 2. (Configuration error)
 */
int init_shmrb(const char* shm_name, size_t capacity, SharedRBHandle* h) {
    if (capacity == 0 || (capacity & (capacity - 1)) != 0) {
	return 101;
    }

    int fd = shm_open(shm_name, O_CREAT | O_RDWR, 0666);
    if (fd < 0) {
	perror("shm_open");
	return 1;
    }

    size_t total_size = sizeof(SharedRB) + (capacity * sizeof(SharedRBSlot));
    if (ftruncate(fd, (off_t)total_size) < 0) {
	perror("ftruncate");
	close(fd);
	return 2;
    }

    SharedRB* ring = mmap(NULL, total_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (ring == MAP_FAILED) {
	perror("mmap");
	return 3;
    }

    atomic_init(&ring->write_idx, 0);
    atomic_init(&ring->read_idx, 0);
    ring->capacity = capacity;

    h->ring = ring;
    h->shm_size = total_size;
    h->shm_name = shm_name;
    h->shm_fd = fd;
    return 0;
}

/* Cleans up a shm ring buffer.
 * # Arguments
 *	h		   - The handle to the buffer meant for destruction.
 *	error_code - Auxillary error codes returned by function calls.
				 See the ##error_code section below.
 * # Return Codes
 *		1 - munmap error
 *		2 - shm_unlink error
 *	## error_code
 *		The code returned from munmap or shm_unlink
 */
int destroy_shmrb(SharedRBHandle* h, int* error_code) {
    if (munmap(h->ring, h->shm_size) < 0) {
	perror("munmap");
	if (error_code) *error_code = errno;
	return 1;
    }

    if (h->shm_fd >= 0 && close(h->shm_fd) < 0) {
	perror("close(shm_fd)");
	if (error_code) *error_code = errno;
	return 2;
    }

    if (shm_unlink(h->shm_name) < 0) {
	perror("shm_unlink");
	if (error_code) *error_code = errno;
	return 2;
    }
    return 0;
}
