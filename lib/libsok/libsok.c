#include "libsok.h"

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* Formats the given data into the given SokPacket struct.
 * # Arguments
 *  xheader - up to 8 bytes for the header.
 *  body    - up to 246 bytes for the packet body.
 *  spk     - pre-allocated packet.
 */
void make_sok_packet(const uint8_t xheader[8], const uint8_t body[246],
                     SokPacket* spk) {
	spk->start = 0x81;
	memcpy(spk->xheader, xheader, sizeof(spk->xheader));
	memcpy(spk->body, body, sizeof(spk->body));
	spk->end = 0x82;
}

/* Stages the given packet (pck) to be transmitted over the socket (sck)
 * # Arguments
 *  sck - Socket to use
 *  pck - Packet to be staged
 *
 * # Return codes
 *  1 - The socket is full
 *
 * # Limits
 *  A single socket can store up to [STSOK_SOCKET_CAP] packets.
 */
int store_packet(StSokSocket* sck, SokPacket* pck) {
	if (sck->len >= STSOK_SOCKET_CAP)
		return 1;

	sck->msgs[sck->len] = pck;
	sck->len++;
	return 0;
}

/* Binds the given static socket (sck) to the filesystem path (path)
 *
 * # Arguments
 *  sck     - The socket to bind
 *  path    - Filesystem path to use
 *
 * # Return
 *  1 - Path too long.
 *  2 - Socket creation failed
 *  3 - binding the socket failed
 *  4 - launching the listener failed
 */
int bind_stsok_socket(StSokSocket* sck, const char* path) {
	size_t max_path_size = sizeof(sck->addr.sun_path) - 1;
	if (strlen(path) > max_path_size)
		return 1;

	memset(sck, 0, sizeof(*sck));
	sck->sock_fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (sck->sock_fd == -1) {
		perror("socket");
		return 2;
	}

	sck->addr.sun_family = AF_UNIX;
	strncpy(sck->addr.sun_path, path, max_path_size);

	unlink(path);
	if (bind(sck->sock_fd, (struct sockaddr*)&sck->addr,
	         sizeof(struct sockaddr_un)) == -1) {
		perror("bind");
		close(sck->sock_fd);
		return 3;
	}

	if (listen(sck->sock_fd, 16) == -1) {
		perror("listen");
		close(sck->sock_fd);
		return 4;
	}

	return 0;
}

static int write_all(int fd, const void* buf, size_t len) {
	const uint8_t* ptr = (const uint8_t*)buf;
	size_t sent = 0;
	while (sent < len) {
		ssize_t n = write(fd, ptr + sent, len - sent);
		if (n <= 0) {
			if (n < 0 && errno == EINTR)
				continue;
			return -1;
		}
		sent += (size_t)n;
	}
	return 0;
}

static int send_packet_with_fds(int client_fd, const SokPacket* pkt, const int* fds, int fd_count) {
	struct iovec iov = { .iov_base = (void*)pkt, .iov_len = sizeof(SokPacket) };

	struct msghdr msg = { 0 };
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;

	char cmsg_buf[CMSG_SPACE(sizeof(int) * STSOK_FD_CAP)];
	memset(cmsg_buf, 0, sizeof(cmsg_buf));

	if (fd_count > 0) {
		size_t fds_bytes = sizeof(int) * (size_t)fd_count;
		msg.msg_control = cmsg_buf;
		msg.msg_controllen = CMSG_SPACE(fds_bytes);

		struct cmsghdr* cmsg = CMSG_FIRSTHDR(&msg);
		cmsg->cmsg_level = SOL_SOCKET;
		cmsg->cmsg_type = SCM_RIGHTS;
		cmsg->cmsg_len = CMSG_LEN(fds_bytes);
		memcpy(CMSG_DATA(cmsg), fds, fds_bytes);
	}

	ssize_t n;
	do {
		n = sendmsg(client_fd, &msg, 0);
	} while (n < 0 && errno == EINTR);

	if (n < 0) {
		return -1;
	}

	/* If sendmsg wrote a partial packet, flush the remaining bytes normally */
	if ((size_t)n < sizeof(SokPacket)) {
		const uint8_t* rem = ((const uint8_t*)pkt) + n;
		return write_all(client_fd, rem, sizeof(SokPacket) - (size_t)n);
	}

	return 0;
}

static void* burst_worker(void* arg) {
	StSokSocket* sck = (StSokSocket*)arg;
	struct pollfd pfd = { .fd = sck->sock_fd, .events = POLLIN };

	while (atomic_load(&sck->running)) {
		int ret = poll(&pfd, 1, 200);
		if (ret < 0) {
			if (errno == EINTR)
				continue;
			perror("poll");
			break;
		}
		if (ret == 0) {
			continue;
		}

		if (pfd.revents & POLLIN) {
			int client_fd = accept(sck->sock_fd, NULL, NULL);
			if (client_fd < 0) {
				if (errno == EINTR)
					continue;
				perror("accept");
				continue;
			}

			for (int i = 0; i < sck->len; i++) {
				int rc;
				if (i == 0 && sck->fd_len > 0) {
					rc = send_packet_with_fds(client_fd, sck->msgs[i], sck->fds,
					                          sck->fd_len);
				} else {
					rc = write_all(client_fd, sck->msgs[i], sizeof(SokPacket));
				}

				if (rc < 0) {
					perror("burst send");
					break;
				}
			}

			close(client_fd);
		}
	}
	return NULL;
}

/* Creates a new listener thread that waits for a connection and sends the
 * staged data to a peer that connects.
 *
 * # Arguments
 *  sck - The socket to start the listener on.
 *
 * # Return codes
 *  1 - creating the pthread failed.
 */
int start_burst_listener(StSokSocket* sck) {
	atomic_store(&sck->running, true);
	if (pthread_create(&sck->thread, NULL, burst_worker, sck) != 0) {
		perror("pthread_create");
		atomic_store(&sck->running, false);
		return 1;
	}
	return 0;
}

void stop_burst_listener(StSokSocket* sck) {
	if (atomic_exchange(&sck->running, false)) {
		pthread_join(sck->thread, NULL);
	}
	if (sck->sock_fd >= 0) {
		close(sck->sock_fd);
		unlink(sck->addr.sun_path);
		sck->sock_fd = -1;
	}
}

/* Store an FD (fd) to be sent by the socket (sck).
 *
 * # Arguments
 *  sck - The socket to use
 *  fd  - The filedescriptor to send
 *
 * # Limits
 *  A single socket can store up to [STSOK_FD_CAP] FDs.
 */
int store_fd(StSokSocket* sck, int fd) {
	if (sck->fd_len >= STSOK_FD_CAP) {
		return 1;
	}
	sck->fds[sck->fd_len] = fd;
	sck->fd_len++;
	return 0;
}
