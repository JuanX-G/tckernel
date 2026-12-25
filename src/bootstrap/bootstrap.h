#ifndef BOOTSTRAP_H
#define BOOTSTRAP_H

#include <stddef.h>

#include "lib/libdbpool/libdbpool.h"
#include "lib/libshmrb/shmrb.h"
#include "lib/libshmrb/sigrb.h"
#include "lib/libsok/libsok.h"
#include "lib/libstr/libstr.h"

typedef struct {
	SharedRBHandle rb;
	SharedSigRBHandle sigrb;
	StSokSocket sok;
	SokPacket init_pkt; /* Kept alive here because StSokSocket stores SokPacket* pointers */
} KernelTransport;

/*
 *	# Return Codes
 *		1 - init_shmrb failed
 *		2 - init_shm_sigrb failed
 *		3 - bind_stsok_socket failed
 *		4 - store_packet / store_fd failed
 *		5 - start_burst_listener failed
 */
int bootstrap_transport(KernelTransport* kt, const char* shm_name, size_t ring_capacity, const char* sock_path, int* err_code);

typedef struct {
	String* dbname;
	String* user;
	String* password;
	String* host;
	String* port;
} BootstrapDBParams;

typedef struct {
	PGConnPool* pool;
} KernelDB;

void teardown_transport(KernelTransport* kt, int* err_code);

#endif
