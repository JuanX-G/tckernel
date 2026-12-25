#ifndef LIBSOK_H_
#define LIBSOK_H_

#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/un.h>

#define STSOK_SOCKET_CAP 16
#define STSOK_FD_CAP 8

/* A single sok packet. */
typedef struct __attribute__((packed)) {  // Pack it, cause alignment is a bitch.
	uint8_t start;                        /* 0x81 */
	uint8_t xheader[8];                   /* user defined header */
	uint8_t body[246];
	uint8_t end; /* 0x82 */
} SokPacket;

/* A static SOK socket. The user will first "stage" packets to be sent
 * and then start a worker to stream them. They may await the worker finish
 * or do other work in the meantime.
 *
 * SOK sockets may hold SOK packets or FDs, sent using SCM_RIGHTS.
 */
typedef struct {
	int sock_fd;
	struct sockaddr_un addr;
	int len;
	SokPacket* msgs[STSOK_SOCKET_CAP];
	int fd_len;
	int fds[STSOK_FD_CAP];
	pthread_t thread;
	atomic_bool running;
} StSokSocket;

void make_sok_packet(const uint8_t xheader[8], const uint8_t body[246], SokPacket* spk);
int store_packet(StSokSocket* sck, SokPacket* pck);
int store_fd(StSokSocket* sck, int fd);
int bind_stsok_socket(StSokSocket* sck, const char* path);
int start_burst_listener(StSokSocket* sck);
void stop_burst_listener(StSokSocket* sck);

#endif
