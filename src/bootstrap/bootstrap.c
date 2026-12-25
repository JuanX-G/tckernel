#include "bootstrap.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "bootstrap.h"
#include "lib/libdbpool/libdbpool.h"
#include "lib/libstr/libstr.h"

int bootstrap_transport(KernelTransport* kt, const char* shm_name,
                        size_t ring_capacity, const char* sock_path,
                        int* err_code) {
	memset(kt, 0, sizeof(*kt));
	kt->rb.shm_fd = -1;
	kt->sigrb.evfd = -1;
	kt->sigrb.epfd = -1;
	kt->sok.sock_fd = -1;

	int rc = init_shmrb(shm_name, ring_capacity, &kt->rb);
	if (rc != 0) {
		if (err_code)
			*err_code = rc;
		return 1;
	}

	rc = init_shm_sigrb(&kt->rb, &kt->sigrb);
	if (rc != 0) {
		if (err_code)
			*err_code = rc;
		goto fail_shmrb;
	}

	rc = bind_stsok_socket(&kt->sok, sock_path);
	if (rc != 0) {
		if (err_code)
			*err_code = rc;
		goto fail_sigrb;
	}

	SharedSigRBExports exp = get_sig_shmrb_exports(&kt->sigrb);

	uint8_t xhdr[8] = { 'S', 'H', 'M', 'I', 'N', 'I', 'T', 1 };
	uint8_t body[246] = { 0 };
	memcpy(body, &exp.shm_size, sizeof(exp.shm_size));
	make_sok_packet(xhdr, body, &kt->init_pkt);

	if (store_packet(&kt->sok, &kt->init_pkt) != 0 ||
	    store_fd(&kt->sok, exp.shm_fd) != 0 ||
	    store_fd(&kt->sok, exp.evfd) != 0) {
		goto fail_sok;
	}

	rc = start_burst_listener(&kt->sok);
	if (rc != 0) {
		if (err_code)
			*err_code = rc;
		goto fail_sok;
	}

	return 0;

fail_sok:
	stop_burst_listener(&kt->sok);
fail_sigrb:
	destroy_shm_sigrb(&kt->sigrb, NULL);
	return 2;
fail_shmrb:
	destroy_shmrb(&kt->rb, NULL);
	return 1;
}

void teardown_transport(KernelTransport* kt, int* err_code) {
	stop_burst_listener(&kt->sok);
	destroy_shm_sigrb(&kt->sigrb, err_code);
}

static int mk_connstr(BootstrapDBParams cfg, String* connstr) {
	str_append_cstr(connstr, "dbname=");
	bool ok = cat_string(connstr, cfg.dbname);
	if (!ok)
		return 1;

	str_append_cstr(connstr, " user=");
	ok = cat_string(connstr, cfg.user);
	if (!ok)
		return 2;

	str_append_cstr(connstr, " password=");
	ok = cat_string(connstr, cfg.password);
	if (!ok)
		return 3;

	str_append_cstr(connstr, " host=");
	ok = cat_string(connstr, cfg.host);
	if (!ok)
		return 4;

	str_append_cstr(connstr, " port=");
	ok = cat_string(connstr, cfg.port);
	if (!ok)
		return 5;

	return 0;
}

int bootstrap_db(KernelDB* kdb, BootstrapDBParams cfg) {
	String* s = string_new(NULL); /* @FREE */
	if (!s)
		return 1;

	int return_code = 0;

	int stat_connstr = mk_connstr(cfg, s);
	if (stat_connstr != 0) {
		return_code = 2;
		goto finish;
	}

	PGConnPool* pool = calloc(1, sizeof(PGConnPool)); /* @FREE */
	if (!pool) {
		return_code = 3;
		goto finish;
	}

	kdb->pool = pool;
	int stat_pool_init = init_pgconn_pool(s, kdb->pool);
	if (stat_pool_init != 0) {
		return_code = 4;
		goto finish;
	}

finish:
	str_free(s);
	return return_code;
}

int destroy_db(KernelDB* kdb) {
	if (kdb->pool) {
		int stat = destroy_pgconn_pool(kdb->pool);
		return stat;
	}
	return 0;
}
