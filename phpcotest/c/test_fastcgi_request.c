#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sys/socket.h>
#include <unistd.h>

#include "php.h"
#include "fastcgi.h"

#define CHECK(cond, ...) do { \
	checks++; \
	if (cond) { \
		fprintf(stderr, "  [PASS] "); \
	} else { \
		fails++; \
		fprintf(stderr, "  [FAIL] "); \
	} \
	fprintf(stderr, __VA_ARGS__); \
	fprintf(stderr, "\n"); \
} while (0)

static int checks;
static int fails;
static int on_accept_calls;
static int on_read_calls;

typedef struct {
	fcgi_request *expected_request;
	int accept_calls;
	int read_calls;
	int close_calls;
	int wrong_request;
} request_hook_state;

static void check_request_hook_owner(fcgi_request *request, request_hook_state *state)
{
	if (request != state->expected_request) {
		state->wrong_request++;
	}
}

static void request_on_accept(fcgi_request *request, void *arg)
{
	request_hook_state *state = arg;
	check_request_hook_owner(request, state);
	state->accept_calls++;
}

static void request_on_read(fcgi_request *request, void *arg)
{
	request_hook_state *state = arg;
	check_request_hook_owner(request, state);
	state->read_calls++;
}

static void request_on_close(fcgi_request *request, void *arg)
{
	request_hook_state *state = arg;
	check_request_hook_owner(request, state);
	state->close_calls++;
}

static void count_on_accept(void)
{
	on_accept_calls++;
}

static void count_on_read(void)
{
	on_read_calls++;
}

static int connect_from(const struct sockaddr_in *server, const char *source_ip)
{
	int fd = socket(AF_INET, SOCK_STREAM, 0);
	struct sockaddr_in local = {0};
	if (fd < 0) return -1;

	local.sin_family = AF_INET;
	if (inet_pton(AF_INET, source_ip, &local.sin_addr) != 1
		|| bind(fd, (const struct sockaddr *) &local, sizeof(local)) < 0
		|| connect(fd, (const struct sockaddr *) server, sizeof(*server)) < 0) {
		close(fd);
		return -1;
	}
	return fd;
}

static int send_all(int fd, const unsigned char *buf, size_t len)
{
	int flags = 0;
#ifdef MSG_NOSIGNAL
	flags |= MSG_NOSIGNAL;
#endif
	while (len) {
		ssize_t n = send(fd, buf, len, flags);
		if (n <= 0) return 0;
		buf += n;
		len -= (size_t) n;
	}
	return 1;
}

static void make_hash_collision_name(unsigned int index, unsigned char name[8])
{
	name[0] = 'A' + (index % 26);
	name[1] = 'A' + ((index / 26) % 26);
	name[2] = 'A' + ((index / (26 * 26)) % 26);
	name[3] = 'x';
	name[4] = 'a';
	name[5] = 'b';
	name[6] = 'y';
	name[7] = 'z';
}

static unsigned char *build_hash_collision_request(unsigned int field_count, size_t *stream_len)
{
	enum { FCGI_HEADER_SIZE = 8, FCGI_BEGIN_RECORD_SIZE = 16, REQUEST_ID = 92 };
	const size_t params_content_len = (size_t) field_count * 10;
	const size_t params_padding_len = (8 - (params_content_len % 8)) % 8;
	const size_t params_offset = FCGI_BEGIN_RECORD_SIZE;
	const size_t terminator_offset = params_offset + FCGI_HEADER_SIZE + params_content_len + params_padding_len;
	unsigned char *stream = calloc(1, FCGI_BEGIN_RECORD_SIZE + FCGI_HEADER_SIZE + params_content_len
		+ params_padding_len + 2 * FCGI_HEADER_SIZE);
	if (!stream) {
		return NULL;
	}

	*stream_len = FCGI_BEGIN_RECORD_SIZE + FCGI_HEADER_SIZE + params_content_len
		+ params_padding_len + 2 * FCGI_HEADER_SIZE;
	stream[0] = 1;
	stream[1] = FCGI_BEGIN_REQUEST;
	stream[3] = REQUEST_ID;
	stream[5] = 8;
	stream[9] = FCGI_RESPONDER;
	stream[params_offset] = 1;
	stream[params_offset + 1] = FCGI_PARAMS;
	stream[params_offset + 3] = REQUEST_ID;
	stream[params_offset + 4] = (params_content_len >> 8) & 0xff;
	stream[params_offset + 5] = params_content_len & 0xff;
	stream[params_offset + 6] = params_padding_len;
	for (unsigned int i = 0; i < field_count; i++) {
		size_t field_offset = params_offset + FCGI_HEADER_SIZE + (size_t) i * 10;
		stream[field_offset] = 8;
		stream[field_offset + 1] = 0;
		make_hash_collision_name(i, stream + field_offset + 2);
	}
	stream[terminator_offset] = 1;
	stream[terminator_offset + 1] = FCGI_PARAMS;
	stream[terminator_offset + 3] = REQUEST_ID;
	stream[terminator_offset + FCGI_HEADER_SIZE] = 1;
	stream[terminator_offset + FCGI_HEADER_SIZE + 1] = FCGI_STDIN;
	stream[terminator_offset + FCGI_HEADER_SIZE + 3] = REQUEST_ID;
	return stream;
}

typedef struct {
	int fd;
	const unsigned char *data;
	size_t len;
	int sent;
} send_thread_args;

static void *send_thread_main(void *arg)
{
	send_thread_args *args = arg;
	args->sent = send_all(args->fd, args->data, args->len);
	shutdown(args->fd, SHUT_WR);
	return NULL;
}

#ifdef PHP_FCGI_TEST_ALLOCATOR
static void test_hash_allocation_failures(int listener)
{
	fcgi_request *req;
	char large_value[5000];
	char key[16];

	fcgi_test_fail_hash_alloc_after(0);
	req = fcgi_init_request(listener, NULL, NULL, NULL);
	CHECK(req == NULL, "request initialization handles initial hash bucket allocation failure");

	fcgi_test_fail_hash_alloc_after(1);
	req = fcgi_init_request(listener, NULL, NULL, NULL);
	CHECK(req == NULL, "request initialization cleans up when initial hash data allocation fails");

	fcgi_test_fail_hash_alloc_after(-1);
	req = fcgi_init_request(listener, NULL, NULL, NULL);
	CHECK(req != NULL, "request initialization succeeds after injected allocation failures");
	if (!req) return;

	CHECK(fcgi_putenv(req, "BASE", 4, "stable") != NULL, "seed hash state before arena allocation failure");
	memset(large_value, 'v', sizeof(large_value) - 1);
	large_value[sizeof(large_value) - 1] = '\0';
	fcgi_test_fail_hash_alloc_after(0);
	CHECK(fcgi_putenv(req, "LARGE", 5, large_value) == NULL,
		"arena growth allocation failure is returned to the caller");
	fcgi_test_fail_hash_alloc_after(-1);
	CHECK(fcgi_getenv(req, "BASE", 4) && !strcmp(fcgi_getenv(req, "BASE", 4), "stable"),
		"arena allocation failure preserves existing hash entries");
	fcgi_test_fail_hash_alloc_after(0);
	CHECK(fcgi_putenv(req, "BASE", 4, large_value) == NULL,
		"failed value replacement reports arena allocation failure");
	fcgi_test_fail_hash_alloc_after(-1);
	CHECK(fcgi_getenv(req, "BASE", 4) && !strcmp(fcgi_getenv(req, "BASE", 4), "stable"),
		"failed value replacement preserves the prior value and length");
	CHECK(fcgi_putenv(req, "LARGE", 5, large_value) != NULL,
		"hash remains usable after an arena allocation failure");

	for (unsigned int i = 0; i < FCGI_HASH_TABLE_SIZE - 2; i++) {
		snprintf(key, sizeof(key), "K%06u", i);
		if (!fcgi_putenv(req, key, (int) strlen(key), "v")) {
			CHECK(0, "populate hash buckets before bucket-growth failure");
			fcgi_destroy_request(req);
			return;
		}
	}
	snprintf(key, sizeof(key), "B%06u", 999u);
	fcgi_test_fail_hash_alloc_after(0);
	CHECK(fcgi_putenv(req, key, (int) strlen(key), "v") == NULL,
		"bucket growth allocation failure is returned to the caller");
	fcgi_test_fail_hash_alloc_after(-1);
	CHECK(fcgi_getenv(req, "BASE", 4) && !strcmp(fcgi_getenv(req, "BASE", 4), "stable"),
		"bucket allocation failure preserves existing hash entries");
	CHECK(fcgi_putenv(req, key, (int) strlen(key), "v") != NULL,
		"hash remains usable after a bucket allocation failure");
	fcgi_destroy_request(req);
}
#endif

int main(void)
{
	int listener = -1, listener2 = -1, client1 = -1, client2 = -1, client3 = -1, client4 = -1, client5 = -1, client6 = -1, client7 = -1, client8 = -1, client9 = -1, client10 = -1, client11 = -1, client12 = -1, client13 = -1, client14 = -1, client15 = -1, client16 = -1, client17 = -1, client18 = -1, client19 = -1, client20 = -1, client21 = -1, client22 = -1, client23 = -1, client24 = -1, client25 = -1, client26 = -1, client27 = -1, client28 = -1, client29 = -1;
	fcgi_request *req1 = NULL, *req2 = NULL, *req3 = NULL, *req4 = NULL, *req5 = NULL, *req6 = NULL, *req7 = NULL, *req8 = NULL, *req9 = NULL, *req10 = NULL, *req11 = NULL, *req12 = NULL, *req13 = NULL, *req14 = NULL, *req15 = NULL, *req16 = NULL, *req17 = NULL, *req18 = NULL, *req19 = NULL, *req20 = NULL, *req21 = NULL;
	fcgi_transport *transport = NULL;
	int legacy_accept_fd = -1;
	pthread_t params_sender;
	int params_sender_started = 0;
	send_thread_args params_sender_args = {0};
	unsigned char *oversized_params_stream = NULL;
	struct sockaddr_in addr = {0};
	socklen_t addr_len = sizeof(addr);
	int flags, read_calls_before_padding;
	const char *peer_ip;
	char stdin_buffer[4] = {'X', 'X', 'X', 'X'};
	request_hook_state req2_hooks = {0};
	request_hook_state req5_hooks = {0};
	const unsigned char records[] = {
		1, 1, 0, 1, 0, 8, 0, 0,
		0, 1, 0, 0, 0, 0, 0, 0,
		1, 4, 0, 1, 0, 0, 0, 0,
		1, 5, 0, 1, 0, 0, 0, 0
	};
	const unsigned char management_record[] = {
		1, 9, 0, 0, 0, 17, 7, 0,
		15, 0, 'F', 'C', 'G', 'I', '_', 'M', 'P', 'X', 'S', '_', 'C', 'O', 'N', 'N', 'S',
		0, 0, 0, 0, 0, 0, 0
	};
	const unsigned char invalid_management_record_id[] = {
		1, 9, 0, 1, 0, 17, 7, 0,
		15, 0, 'F', 'C', 'G', 'I', '_', 'M', 'P', 'X', 'S', '_', 'C', 'O', 'N', 'N', 'S',
		0, 0, 0, 0, 0, 0, 0
	};
	const unsigned char zero_id_begin_records[] = {
		1, 1, 0, 0, 0, 8, 0, 0,
		0, 1, 0, 0, 0, 0, 0, 0,
		1, 4, 0, 0, 0, 0, 0, 0
	};
	const unsigned char filter_begin_records[] = {
		1, 1, 0, 81, 0, 8, 0, 0,
		0, 3, 0, 0, 0, 0, 0, 0,
		1, 4, 0, 81, 0, 0, 0, 0,
		1, 5, 0, 81, 0, 4, 0, 0, 'B', 'O', 'D', 'Y',
		1, 8, 0, 81, 0, 4, 0, 0, 'D', 'A', 'T', 'A'
	};
	const unsigned char overflowing_param_lengths[] = {
		1, 1, 0, 91, 0, 8, 0, 0,
		0, 1, 0, 0, 0, 0, 0, 0,
		1, 4, 0, 91, 0, 6, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 1,
		1, 4, 0, 91, 0, 0, 0, 0
	};
	const unsigned char missing_params_terminator_records[] = {
		1, 1, 0, 71, 0, 8, 0, 0,
		0, 1, 0, 0, 0, 0, 0, 0,
		1, 5, 0, 71, 0, 0, 0, 0
	};
	const unsigned char missing_params_terminator_after_data_records[] = {
		1, 1, 0, 72, 0, 8, 0, 0,
		0, 1, 0, 0, 0, 0, 0, 0,
		1, 4, 0, 72, 0, 4, 0, 0, 1, 1, 'A', 'x',
		1, 5, 0, 72, 0, 0, 0, 0
	};
	const unsigned char keepalive_request_id_2[] = {
		1, 1, 0, 2, 0, 8, 0, 0,
		0, 1, 0, 0, 0, 0, 0, 0,
		1, 4, 0, 2, 0, 0, 0, 0,
		1, 5, 0, 2, 0, 0, 0, 0
	};
	const unsigned char invalid_record[] = {1, 2, 0, 1, 0, 0, 0, 0};
	const unsigned char invalid_version_record[] = {2, 1, 0, 1, 0, 8, 0, 0};
	const unsigned char mismatched_params_records[] = {
		1, 1, 0, 11, 0, 8, 0, 0,
		0, 1, 0, 0, 0, 0, 0, 0,
		1, 4, 0, 12, 0, 0, 0, 0
	};
	const unsigned char mismatched_stdin_records[] = {
		1, 1, 0, 13, 0, 8, 0, 0,
		0, 1, 0, 0, 0, 0, 0, 0,
		1, 4, 0, 13, 0, 0, 0, 0,
		1, 5, 0, 14, 0, 4, 0, 0, 'D', 'A', 'T', 'A'
	};
	const unsigned char mismatched_empty_stdin_records[] = {
		1, 1, 0, 21, 0, 8, 0, 0,
		0, 1, 1, 0, 0, 0, 0, 0,
		1, 4, 0, 21, 0, 0, 0, 0,
		1, 5, 0, 22, 0, 0, 0, 0,
		1, 1, 0, 23, 0, 8, 0, 0,
		0, 1, 0, 0, 0, 0, 0, 0,
		1, 4, 0, 23, 0, 0, 0, 0,
		1, 5, 0, 23, 0, 0, 0, 0
	};
	const unsigned char padded_keepalive_records[] = {
		1, 1, 0, 31, 0, 8, 0, 0,
		0, 1, 1, 0, 0, 0, 0, 0,
		1, 4, 0, 31, 0, 0, 0, 0,
		1, 5, 0, 31, 0, 0, 3, 0, 0xaa, 0xbb, 0xcc
	};
	const unsigned char request_after_padding_records[] = {
		1, 1, 0, 32, 0, 8, 0, 0,
		0, 1, 1, 0, 0, 0, 0, 0,
		1, 4, 0, 32, 0, 0, 0, 0,
		1, 5, 0, 32, 0, 0, 0, 0
	};
	const unsigned char truncated_padding_records[] = {
		1, 1, 0, 41, 0, 8, 0, 0,
		0, 1, 1, 0, 0, 0, 0, 0,
		1, 4, 0, 41, 0, 0, 0, 0,
		1, 5, 0, 41, 0, 0, 3, 0, 0xee
	};
	const unsigned char padded_params_terminator_records[] = {
		1, 1, 0, 51, 0, 8, 0, 0,
		0, 1, 1, 0, 0, 0, 0, 0,
		1, 4, 0, 51, 0, 0, 3, 0, 0xa1, 0xa2, 0xa3,
		1, 5, 0, 51, 0, 4, 0, 0, 'B', 'O', 'D', 'Y'
	};
	const unsigned char three_char_param_records[] = {
		1, 1, 0, 61, 0, 8, 0, 0,
		0, 1, 1, 0, 0, 0, 0, 0,
		1, 4, 0, 61, 0, 6, 0, 0, 3, 1, 'A', 'B', 'C', 'x',
		1, 4, 0, 61, 0, 0, 0, 0,
		1, 5, 0, 61, 0, 0, 0, 0
	};

	fprintf(stderr, "== FastCGI request-local state and hook ownership test ==\n");
	listener = socket(AF_INET, SOCK_STREAM, 0);
	CHECK(listener >= 0, "create listener");
	if (listener < 0) goto done;

	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	CHECK(bind(listener, (struct sockaddr *) &addr, sizeof(addr)) == 0, "bind loopback listener");
	CHECK(listen(listener, 4) == 0, "listen");
	CHECK(getsockname(listener, (struct sockaddr *) &addr, &addr_len) == 0, "read listener address");

	flags = fcntl(listener, F_GETFL, 0);
	CHECK(flags >= 0 && fcntl(listener, F_SETFL, flags | O_NONBLOCK) == 0, "set listener nonblocking");
	req1 = fcgi_init_request(listener, count_on_accept, count_on_read, NULL);
	req2 = fcgi_init_request_ex(listener, request_on_accept, request_on_read, request_on_close, &req2_hooks);
	if (req2) {
		req2_hooks.expected_request = req2;
	}
	req3 = fcgi_init_request(listener, NULL, count_on_read, NULL);
	req4 = fcgi_init_request(listener, NULL, count_on_read, NULL);
	req5 = fcgi_init_request_ex(listener, request_on_accept, request_on_read, request_on_close, &req5_hooks);
	if (req5) {
		req5_hooks.expected_request = req5;
	}
	listener2 = socket(AF_INET, SOCK_STREAM, 0);
	req6 = listener2 >= 0 ? fcgi_init_request(listener2, NULL, NULL, NULL) : NULL;
	req7 = fcgi_init_request(listener, NULL, NULL, NULL);
	req8 = fcgi_init_request(listener, count_on_accept, count_on_read, NULL);
	req9 = fcgi_init_request(listener, NULL, NULL, NULL);
	req10 = fcgi_init_request(listener, NULL, NULL, NULL);
	req11 = fcgi_init_request(listener, NULL, NULL, NULL);
	req12 = fcgi_init_request(listener, NULL, NULL, NULL);
	req13 = fcgi_init_request(listener, NULL, NULL, NULL);
	req14 = fcgi_init_request(listener, NULL, NULL, NULL);
	req15 = fcgi_init_request(listener, NULL, NULL, NULL);
	req16 = fcgi_init_request(listener, NULL, NULL, NULL);
	req17 = fcgi_init_request(listener, NULL, NULL, NULL);
	req18 = fcgi_init_request(listener, NULL, NULL, NULL);
	req19 = fcgi_init_request(listener, NULL, NULL, NULL);
	req20 = fcgi_init_request(listener, NULL, NULL, NULL);
	req21 = fcgi_init_request(listener, NULL, NULL, NULL);
	CHECK(req1 != NULL && req2 != NULL && req3 != NULL && req4 != NULL && req5 != NULL && req6 != NULL && req7 != NULL && req8 != NULL && req9 != NULL && req10 != NULL && req11 != NULL && req12 != NULL && req13 != NULL && req14 != NULL && req15 != NULL && req16 != NULL && req17 != NULL && req18 != NULL && req19 != NULL && req20 != NULL && req21 != NULL, "allocate independent request objects");
	if (!req1 || !req2 || !req3 || !req4 || !req5 || !req6 || !req7 || !req8 || !req9 || !req10 || !req11 || !req12 || !req13 || !req14 || !req15 || !req16 || !req17 || !req18 || !req19 || !req20 || !req21) goto done;
	(void) fcgi_is_fastcgi();
#ifdef PHP_FCGI_TEST_ALLOCATOR
	test_hash_allocation_failures(listener);
#endif

	CHECK(!fcgi_request_log_started(req1) && !fcgi_request_log_started(req2), "new requests start with independent empty log state");
	fcgi_request_set_log_started(req1, 1);
	CHECK(fcgi_request_log_started(req1) && !fcgi_request_log_started(req2), "first request log state does not leak to second request");
	fcgi_request_set_log_started(req2, 1);
	CHECK(fcgi_request_log_started(req1) && fcgi_request_log_started(req2), "both requests retain their own log state");
	fcgi_request_set_log_started(req1, 0);
	CHECK(!fcgi_request_log_started(req1) && fcgi_request_log_started(req2), "keepalive request reset does not clear another request state");

	CHECK(fcgi_accept_conn(req1) == 0, "empty nonblocking listener returns no-connection");
	CHECK(on_accept_calls == 0, "EAGAIN does not fire the blocking accept hook");
	fcgi_request_on_accept(req1);
	CHECK(on_accept_calls == 1, "watcher owner explicitly marks its idle/accepting transition once");
	fcgi_request_on_accept(req2);
	CHECK(req2_hooks.accept_calls == 1 && req2_hooks.wrong_request == 0, "request-aware accept hook receives its owning request and argument");
	client1 = connect_from(&addr, "127.0.0.1");
	CHECK(client1 >= 0, "connect first client from 127.0.0.1");
	CHECK(fcgi_accept_conn(req1) == 1, "accept first client");
	CHECK(on_accept_calls == 1, "successful nonblocking accept does not repeat the caller's idle transition");
	CHECK(send_all(client1, records, sizeof(records)), "send first FastCGI BEGIN/PARAMS records");
	CHECK(fcgi_read_request(req1) == 1, "parse first application request");
	CHECK(on_read_calls == 1, "legacy read hook runs once after a valid BEGIN_REQUEST");
	CHECK(req2_hooks.read_calls == 0 && req2_hooks.close_calls == 0, "events for the first request do not reach the second request hooks");
	CHECK(fcgi_request_skip_empty_stdin(req1) == 1, "consume queued empty STDIN terminator before keepalive wait");
	CHECK(send_all(client1, keepalive_request_id_2, sizeof(keepalive_request_id_2)), "send second keepalive request with a new request ID");
	CHECK(fcgi_read_request(req1) == 1, "accept a new request ID on the same keepalive connection");
	CHECK(fcgi_request_skip_empty_stdin(req1) == 1, "consume the second request's matching STDIN terminator");
	CHECK(on_read_calls == 2, "each valid keepalive BEGIN_REQUEST triggers one application read hook");
	peer_ip = fcgi_get_client_ip(req1);
	CHECK(peer_ip && strcmp(peer_ip, "127.0.0.1") == 0, "first request keeps peer IP 127.0.0.1");

	client2 = connect_from(&addr, "127.0.0.2");
	CHECK(client2 >= 0, "connect second client from 127.0.0.2");
	CHECK(fcgi_accept_conn(req2) == 1, "accept second client");
	CHECK(send_all(client2, records, sizeof(records)), "send second FastCGI BEGIN/PARAMS records");
	CHECK(fcgi_read_request(req2) == 1, "parse second application request");
	CHECK(on_read_calls == 2 && req2_hooks.read_calls == 1 && req2_hooks.wrong_request == 0, "request-aware read hook is called with only its owning request");
	CHECK(fcgi_request_skip_empty_stdin(req2) == 1, "second keepalive connection has its empty STDIN terminator skipped");
	peer_ip = fcgi_get_client_ip(req2);
	CHECK(peer_ip && strcmp(peer_ip, "127.0.0.2") == 0, "second request keeps peer IP 127.0.0.2");
	peer_ip = fcgi_get_client_ip(req1);
	CHECK(peer_ip && strcmp(peer_ip, "127.0.0.1") == 0, "second accept did not overwrite first request peer IP");

	client3 = connect_from(&addr, "127.0.0.3");
	CHECK(client3 >= 0, "connect management-record client");
	CHECK(fcgi_accept_conn(req3) == 1, "accept management-record client");
	CHECK(send_all(client3, management_record, sizeof(management_record)), "send FCGI_GET_VALUES management record");
	CHECK(fcgi_read_request(req3) == 2, "handle management record without starting an app request");
	{
		unsigned char large_record[16 + 8 + FCGI_MAX_LENGTH + 1 + 8 + 8];

		memset(large_record, 0, sizeof(large_record));
		large_record[0] = 1;
		large_record[1] = 9;
		large_record[4] = 0xff;
		large_record[5] = 0xff;
		large_record[6] = 1;
		large_record[8] = 1;
		large_record[9] = 0x80;
		large_record[11] = 0xff;
		large_record[12] = 0xf9;
		large_record[13] = 'x';
		memset(large_record + 14, 'v', 65529);
		large_record[8 + FCGI_MAX_LENGTH] = 0x5a;
		CHECK(send_all(client3, large_record, 8 + FCGI_MAX_LENGTH + 1),
			"send maximum-length FCGI_GET_VALUES content with one padding byte");
		CHECK(fcgi_read_request(req3) == 2,
			"accept management record whose content length plus padding exceeds the content limit");

		{
			enum { MANAGEMENT_FIELDS_OVER_LIMIT = 8193, FCGI_HEADER_SIZE = 8 };
			const size_t content_len = MANAGEMENT_FIELDS_OVER_LIMIT * 4u;
			const size_t record_len = FCGI_HEADER_SIZE + content_len;
			unsigned char *many_fields = calloc(1, record_len);

			CHECK(many_fields != NULL, "allocate FCGI_GET_VALUES field-count limit fixture");
			if (!many_fields) goto done;
			many_fields[0] = 1;
			many_fields[1] = 9;
			many_fields[4] = (content_len >> 8) & 0xff;
			many_fields[5] = content_len & 0xff;
			for (unsigned int i = 0; i < MANAGEMENT_FIELDS_OVER_LIMIT; i++) {
				size_t offset = FCGI_HEADER_SIZE + i * 4u;
				many_fields[offset] = 2;
				many_fields[offset + 1] = 0;
				many_fields[offset + 2] = (i >> 8) & 0xff;
				many_fields[offset + 3] = i & 0xff;
			}
			CHECK(send_all(client3, many_fields, record_len),
				"send one FCGI_GET_VALUES record with 8193 distinct variables");
			CHECK(fcgi_read_request(req3) == 0,
				"reject FCGI_GET_VALUES exceeding the shared field-count limit");
			free(many_fields);
		}

		memset(large_record, 0, sizeof(large_record));
		large_record[0] = 1;
		large_record[1] = 1;
		large_record[3] = 73;
		large_record[5] = 8;
		large_record[9] = 1;
		large_record[16] = 1;
		large_record[17] = 4;
		large_record[19] = 73;
		large_record[20] = 0xff;
		large_record[21] = 0xff;
		large_record[22] = 1;
		large_record[24] = 1;
		large_record[25] = 0x80;
		large_record[27] = 0xff;
		large_record[28] = 0xf9;
		large_record[29] = 'x';
		memset(large_record + 30, 'v', 65529);
		large_record[24 + FCGI_MAX_LENGTH] = 0x5a;
		large_record[16 + 8 + FCGI_MAX_LENGTH + 1] = 1;
		large_record[16 + 8 + FCGI_MAX_LENGTH + 1 + 1] = 4;
		large_record[16 + 8 + FCGI_MAX_LENGTH + 1 + 3] = 73;
		large_record[16 + 8 + FCGI_MAX_LENGTH + 1 + 8] = 1;
		large_record[16 + 8 + FCGI_MAX_LENGTH + 1 + 9] = 5;
		large_record[16 + 8 + FCGI_MAX_LENGTH + 1 + 11] = 73;
		client15 = connect_from(&addr, "127.0.0.15");
		CHECK(client15 >= 0, "connect application request with maximum PARAMS content plus padding");
		CHECK(fcgi_accept_conn(req15) == 1, "accept application request with maximum PARAMS content plus padding");
		CHECK(send_all(client15, large_record, sizeof(large_record)),
			"send maximum-length PARAMS record, terminator and empty STDIN");
		CHECK(fcgi_read_request(req15) == 1,
			"accept application PARAMS whose content length plus padding exceeds the content limit");
		{
			char *large_value = fcgi_getenv(req15, "x", 1);
			CHECK(large_value && strlen(large_value) == 65529 && large_value[0] == 'v'
				&& large_value[65528] == 'v',
				"preserve maximum-length PARAMS value across record padding");
		}
	}
	CHECK(send_all(client3, invalid_management_record_id, sizeof(invalid_management_record_id)),
		"send FCGI_GET_VALUES management record with a nonzero request ID");
	CHECK(fcgi_read_request(req3) == 0, "reject management record with a nonzero request ID");
	CHECK(on_read_calls == 2 && req2_hooks.read_calls == 1, "management records do not count as application requests");

	client4 = connect_from(&addr, "127.0.0.4");
	CHECK(client4 >= 0, "connect malformed-record client");
	CHECK(fcgi_accept_conn(req4) == 1, "accept malformed-record client");
	CHECK(send_all(client4, invalid_record, sizeof(invalid_record)), "send unsupported FastCGI record");
	CHECK(fcgi_read_request(req4) == 0, "reject unsupported record");
	CHECK(send_all(client4, invalid_version_record, sizeof(invalid_version_record)), "send FastCGI record with unsupported version");
	CHECK(fcgi_read_request(req4) == 0, "reject FastCGI versions other than v1");
	CHECK(on_read_calls == 2 && req2_hooks.read_calls == 1, "unsupported type and version do not trigger application hooks");
	CHECK(send_all(client4, mismatched_params_records, sizeof(mismatched_params_records)), "send PARAMS record with a different request ID");
	CHECK(fcgi_read_request(req4) == 0, "reject PARAMS records whose request ID differs from BEGIN_REQUEST");
	CHECK(send_all(client4, mismatched_stdin_records, sizeof(mismatched_stdin_records)), "send STDIN record with a different request ID");
	CHECK(fcgi_read_request(req4) == 1, "parse BEGIN_REQUEST before checking STDIN request ID");
	CHECK(fcgi_read(req4, stdin_buffer, sizeof(stdin_buffer)) == 0
		&& memcmp(stdin_buffer, "XXXX", sizeof(stdin_buffer)) == 0,
		"reject mismatched STDIN without consuming its body");

	client12 = connect_from(&addr, "127.0.0.12");
	CHECK(client12 >= 0, "connect application request using reserved request ID zero");
	CHECK(fcgi_accept_conn(req12) == 1, "accept application request using reserved request ID zero");
	CHECK(send_all(client12, zero_id_begin_records, sizeof(zero_id_begin_records)),
		"send responder BEGIN_REQUEST with reserved request ID zero");
	read_calls_before_padding = on_read_calls;
	CHECK(fcgi_read_request(req12) == 0, "reject application request with reserved request ID zero");
	CHECK(on_read_calls == read_calls_before_padding && req2_hooks.read_calls == 1,
		"reserved request ID zero does not trigger application hooks");

	client13 = connect_from(&addr, "127.0.0.13");
	CHECK(client13 >= 0, "connect request missing the empty PARAMS terminator");
	CHECK(fcgi_accept_conn(req13) == 1, "accept request missing the empty PARAMS terminator");
	CHECK(send_all(client13, missing_params_terminator_records, sizeof(missing_params_terminator_records)),
		"send BEGIN_REQUEST followed directly by STDIN without empty PARAMS terminator");
	CHECK(fcgi_read_request(req13) == 0, "reject request without the required empty PARAMS terminator");

	client14 = connect_from(&addr, "127.0.0.14");
	CHECK(client14 >= 0, "connect request with PARAMS data but no terminator");
	CHECK(fcgi_accept_conn(req14) == 1, "accept request with PARAMS data but no terminator");
	CHECK(send_all(client14, missing_params_terminator_after_data_records,
		sizeof(missing_params_terminator_after_data_records)),
		"send nonempty PARAMS followed directly by STDIN without empty PARAMS terminator");
	CHECK(fcgi_read_request(req14) == 0, "reject nonempty PARAMS stream without its empty terminator");

	client7 = connect_from(&addr, "127.0.0.7");
	CHECK(client7 >= 0, "connect mismatched empty STDIN client");
	CHECK(fcgi_accept_conn(req7) == 1, "accept mismatched empty STDIN client");
	CHECK(send_all(client7, mismatched_empty_stdin_records, sizeof(mismatched_empty_stdin_records)), "send empty STDIN terminator with a different request ID");
	CHECK(fcgi_read_request(req7) == 1, "parse request before checking empty STDIN request ID");
	CHECK(fcgi_request_skip_empty_stdin(req7) == 0, "do not consume an empty STDIN record owned by another request ID");
	read_calls_before_padding = on_read_calls;
	CHECK(fcgi_read_request(req7) == 0,
		"reject mismatched empty STDIN before accepting the following keepalive request");
	CHECK(on_read_calls == read_calls_before_padding,
		"mismatched empty STDIN does not dispatch the following request ID");

	read_calls_before_padding = on_read_calls;
	client8 = connect_from(&addr, "127.0.0.8");
	CHECK(client8 >= 0, "connect keepalive client with padded empty STDIN");
	CHECK(fcgi_accept_conn(req8) == 1, "accept keepalive client with padded empty STDIN");
	CHECK(send_all(client8, padded_keepalive_records, sizeof(padded_keepalive_records)), "send request with padded empty STDIN terminator");
	CHECK(fcgi_read_request(req8) == 1, "parse request preceding padded empty STDIN");
	CHECK(send_all(client8, request_after_padding_records, sizeof(request_after_padding_records)), "send next request after padded empty STDIN");
	CHECK(fcgi_read_request(req8) == 1, "consume empty STDIN padding before parsing the next keepalive request");
	CHECK(fcgi_request_skip_empty_stdin(req8) == 1, "consume the next keepalive request's empty STDIN terminator");
	CHECK(on_read_calls == read_calls_before_padding + 2, "both requests separated by padded STDIN are independently dispatched");

	client9 = connect_from(&addr, "127.0.0.9");
	CHECK(client9 >= 0, "connect client with truncated empty STDIN padding");
	CHECK(fcgi_accept_conn(req9) == 1, "accept client with truncated empty STDIN padding");
	CHECK(send_all(client9, truncated_padding_records, sizeof(truncated_padding_records)), "send request with truncated empty STDIN padding");
	shutdown(client9, SHUT_WR);
	CHECK(fcgi_read_request(req9) == 1, "parse request before detecting truncated empty STDIN padding");
	CHECK(fcgi_request_skip_empty_stdin(req9) == FCGI_REQUEST_SKIP_INCOMPLETE,
		"identify an empty STDIN terminator whose declared padding is only partially queued");
	CHECK(fcgi_read_request(req9) == 0, "reject truncated empty STDIN padding instead of reading a misaligned next header");

	client10 = connect_from(&addr, "127.0.0.10");
	CHECK(client10 >= 0, "connect request with padded empty PARAMS terminator");
	CHECK(fcgi_accept_conn(req10) == 1, "accept request with padded empty PARAMS terminator");
	CHECK(send_all(client10, padded_params_terminator_records, sizeof(padded_params_terminator_records)),
		"send request with padding on empty FCGI_PARAMS terminator followed by body");
	CHECK(fcgi_read_request(req10) == 1, "parse request across padded empty FCGI_PARAMS terminator");
	CHECK(fcgi_read(req10, stdin_buffer, sizeof(stdin_buffer)) == sizeof(stdin_buffer)
		&& memcmp(stdin_buffer, "BODY", sizeof(stdin_buffer)) == 0,
		"consume PARAMS terminator padding before reading the following STDIN body");

	client11 = connect_from(&addr, "127.0.0.11");
	CHECK(client11 >= 0, "connect request with a three-character parameter name");
	CHECK(fcgi_accept_conn(req11) == 1, "accept request with a three-character parameter name");
	CHECK(send_all(client11, three_char_param_records, sizeof(three_char_param_records)),
		"send FastCGI PARAMS variable ABC=x");
	CHECK(fcgi_read_request(req11) == 1, "parse FastCGI request with a three-character environment name");
	CHECK(fcgi_getenv(req11, "ABC", 3) && !strcmp(fcgi_getenv(req11, "ABC", 3), "x"),
		"lookup three-character environment name independently of its first value byte");

	client16 = connect_from(&addr, "127.0.0.16");
	CHECK(client16 >= 0, "connect unsupported FastCGI FILTER role client");
	CHECK(fcgi_accept_conn(req16) == 1, "accept unsupported FastCGI FILTER role client");
	CHECK(send_all(client16, filter_begin_records, sizeof(filter_begin_records)),
		"send FastCGI FILTER request with both STDIN and unsupported DATA streams");
	read_calls_before_padding = on_read_calls;
	CHECK(fcgi_read_request(req16) == 0, "reject unsupported FastCGI FILTER role before application dispatch");
	{
		unsigned char response[16];
		ssize_t response_len = recv(client16, response, sizeof(response), MSG_WAITALL);
		CHECK(response_len == sizeof(response) && response[0] == 1 && response[1] == 3
			&& response[2] == 0 && response[3] == 81 && response[4] == 0
			&& response[5] == 8 && response[6] == 0 && response[12] == 3,
			"respond to unsupported FILTER role with FCGI_END_REQUEST UNKNOWN_ROLE");
	}
	CHECK(on_read_calls == read_calls_before_padding,
		"unsupported FILTER role does not trigger the application read hook");

	client17 = connect_from(&addr, "127.0.0.17");
	CHECK(client17 >= 0, "connect FastCGI request with overflowing PARAMS lengths");
	CHECK(fcgi_accept_conn(req17) == 1, "accept FastCGI request with overflowing PARAMS lengths");
	CHECK(send_all(client17, overflowing_param_lengths, sizeof(overflowing_param_lengths)),
		"send PARAMS name length UINT_MAX and value length one with no field bytes");
	CHECK(fcgi_read_request(req17) == 0, "reject overflowing PARAMS lengths before out-of-bounds access");
	fcgi_close(req17, 1, 0);
	close(client17);
	client17 = connect_from(&addr, "127.0.0.17");
	{
		const unsigned char empty_get_values[] = {1, 9, 0, 0, 0, 0, 0, 0};
		unsigned char response[8] = {0};
		ssize_t response_len;
		CHECK(client17 >= 0 && fcgi_accept_conn(req17) == 1,
			"accept request for empty GET_VALUES with a read deadline");
		CHECK(fcgi_request_set_read_timeout_ms(req17, 50) == 0,
			"set a short read deadline for empty GET_VALUES");
		CHECK(send_all(client17, empty_get_values, sizeof(empty_get_values)),
			"send empty FCGI_GET_VALUES record and keep the connection open");
		CHECK(fcgi_read_request(req17) == 2,
			"answer empty GET_VALUES without waiting for nonexistent content bytes");
		(void) fcgi_request_set_read_timeout_ms(req17, 0);
		response_len = recv(client17, response, sizeof(response), MSG_WAITALL);
		CHECK(response_len == sizeof(response) && response[0] == 1 && response[1] == 10
			&& response[2] == 0 && response[3] == 0 && response[4] == 0
			&& response[5] == 0 && response[6] == 0,
			"return an empty FCGI_GET_VALUES_RESULT promptly");
	}
	for (unsigned int field_count = 256; field_count <= 257; field_count++) {
		size_t collision_stream_len = 0;
		unsigned char *collision_stream = build_hash_collision_request(field_count, &collision_stream_len);
		unsigned char last_name[8];
		CHECK(collision_stream != NULL, "allocate %u same-hash FastCGI PARAMS fixture", field_count);
		if (!collision_stream) goto done;
		fcgi_close(req17, 1, 0);
		close(client17);
		client17 = connect_from(&addr, "127.0.0.17");
		if (client17 < 0) {
			CHECK(0, "connect request with %u distinct same-hash PARAMS names", field_count);
			free(collision_stream);
			goto done;
		}
		int accepted = fcgi_accept_conn(req17);
		CHECK(accepted == 1, "accept request with %u distinct same-hash PARAMS names", field_count);
		if (accepted != 1) {
			close(client17);
			client17 = -1;
			free(collision_stream);
			goto done;
		}
		int sent = send_all(client17, collision_stream, collision_stream_len);
		CHECK(sent, "send %u distinct FastCGI PARAMS names that collide in one hash bucket", field_count);
		if (!sent) {
			fcgi_close(req17, 1, 0);
			close(client17);
			client17 = -1;
			free(collision_stream);
			goto done;
		}
		if (field_count == 256) {
			CHECK(fcgi_read_request(req17) == 1,
				"accept a PARAMS collision chain at the configured limit");
			make_hash_collision_name(field_count - 1, last_name);
			CHECK(fcgi_getenv(req17, (const char *) last_name, sizeof(last_name))
				&& !*fcgi_getenv(req17, (const char *) last_name, sizeof(last_name)),
				"preserve lookup of the last name in an accepted collision chain");
		} else {
			CHECK(fcgi_read_request(req17) == 0,
				"reject a PARAMS hash chain exceeding the collision-work bound");
		}
		fcgi_close(req17, 1, 0);
		close(client17);
		client17 = -1;
		free(collision_stream);
	}

#ifdef PHP_FCGI_TEST_ALLOCATOR
	{
		enum { FCGI_HEADER_SIZE = 8, FCGI_BEGIN_RECORD_SIZE = 16, PARAMS_CONTENT_SIZE = 5010 };
		unsigned char parser_oom_stream[FCGI_BEGIN_RECORD_SIZE + FCGI_HEADER_SIZE + PARAMS_CONTENT_SIZE + 2 * FCGI_HEADER_SIZE] = {0};
		unsigned char *params = parser_oom_stream + FCGI_BEGIN_RECORD_SIZE + FCGI_HEADER_SIZE;
		size_t terminator_offset = FCGI_BEGIN_RECORD_SIZE + FCGI_HEADER_SIZE + PARAMS_CONTENT_SIZE;

		parser_oom_stream[0] = 1;
		parser_oom_stream[1] = 1;
		parser_oom_stream[3] = 19;
		parser_oom_stream[5] = 8;
		parser_oom_stream[9] = FCGI_RESPONDER;
		parser_oom_stream[16] = 1;
		parser_oom_stream[17] = FCGI_PARAMS;
		parser_oom_stream[19] = 19;
		parser_oom_stream[20] = (PARAMS_CONTENT_SIZE >> 8) & 0xff;
		parser_oom_stream[21] = PARAMS_CONTENT_SIZE & 0xff;
		params[0] = 5;
		params[1] = 0x80;
		params[2] = 0;
		params[3] = 0x13;
		params[4] = 0x88;
		memcpy(params + 5, "LARGE", 5);
		memset(params + 10, 'v', 5000);
		parser_oom_stream[terminator_offset] = 1;
		parser_oom_stream[terminator_offset + 1] = FCGI_PARAMS;
		parser_oom_stream[terminator_offset + 3] = 19;
		parser_oom_stream[terminator_offset + FCGI_HEADER_SIZE] = 1;
		parser_oom_stream[terminator_offset + FCGI_HEADER_SIZE + 1] = FCGI_STDIN;
		parser_oom_stream[terminator_offset + FCGI_HEADER_SIZE + 3] = 19;

		client19 = connect_from(&addr, "127.0.0.19");
		CHECK(client19 >= 0 && fcgi_accept_conn(req19) == 1, "accept request for PARAMS arena OOM test");
		CHECK(send_all(client19, parser_oom_stream, sizeof(parser_oom_stream)),
			"send valid PARAMS request requiring an arena expansion");
		fcgi_test_fail_hash_alloc_after(0);
		CHECK(fcgi_read_request(req19) == 0, "fail request parsing cleanly when PARAMS arena expansion runs out of memory");
		fcgi_test_fail_hash_alloc_after(-1);
		CHECK(fcgi_getenv(req19, "FCGI_ROLE", 9) && !strcmp(fcgi_getenv(req19, "FCGI_ROLE", 9), "RESPONDER"),
			"PARAMS allocation failure preserves the already registered FastCGI role");
		fcgi_close(req19, 1, 0);
		close(client19);
		client19 = -1;
	}
#endif

	{
		enum { PARAMS_RECORDS_OVER_LIMIT = 17, FCGI_HEADER_SIZE = 8, FCGI_BEGIN_RECORD_SIZE = 16 };
		const size_t record_size = FCGI_HEADER_SIZE + FCGI_MAX_LENGTH;
		const size_t stream_size = FCGI_BEGIN_RECORD_SIZE
			+ PARAMS_RECORDS_OVER_LIMIT * record_size + 2 * FCGI_HEADER_SIZE;
		size_t pos = 0;
		int sender_result;

		oversized_params_stream = calloc(1, stream_size);
		CHECK(oversized_params_stream != NULL, "allocate oversized multi-record PARAMS stream");
		if (!oversized_params_stream) goto done;
		oversized_params_stream[0] = 1;
		oversized_params_stream[1] = 1;
		oversized_params_stream[3] = 18;
		oversized_params_stream[5] = 8;
		oversized_params_stream[9] = FCGI_RESPONDER;
		pos = FCGI_BEGIN_RECORD_SIZE;
		for (int i = 0; i < PARAMS_RECORDS_OVER_LIMIT; i++) {
			unsigned char *header = oversized_params_stream + pos;
			unsigned char *content = header + FCGI_HEADER_SIZE;

			header[0] = 1;
			header[1] = FCGI_PARAMS;
			header[3] = 18;
			header[4] = 0xff;
			header[5] = 0xff;
			content[0] = 1;
			content[1] = 0x80;
			content[2] = 0;
			content[3] = 0xff;
			content[4] = 0xf9;
			content[5] = 'x';
			memset(content + 6, 'v', 65529);
			pos += record_size;
		}
		oversized_params_stream[pos] = 1;
		oversized_params_stream[pos + 1] = FCGI_PARAMS;
		oversized_params_stream[pos + 3] = 18;
		pos += FCGI_HEADER_SIZE;
		oversized_params_stream[pos] = 1;
		oversized_params_stream[pos + 1] = FCGI_STDIN;
		oversized_params_stream[pos + 3] = 18;

		client18 = connect_from(&addr, "127.0.0.18");
		CHECK(client18 >= 0, "connect request with excessive aggregate PARAMS data");
		CHECK(fcgi_accept_conn(req18) == 1, "accept request with excessive aggregate PARAMS data");
		params_sender_args.fd = client18;
		params_sender_args.data = oversized_params_stream;
		params_sender_args.len = stream_size;
		sender_result = pthread_create(&params_sender, NULL, send_thread_main, &params_sender_args);
		CHECK(sender_result == 0, "start concurrent sender for multi-record PARAMS limit test");
		if (sender_result != 0) {
			goto done;
		}
		params_sender_started = 1;
		CHECK(fcgi_read_request(req18) == 0,
			"reject aggregate PARAMS content exceeding the per-request memory budget");
		fcgi_close(req18, 1, 0);
		pthread_join(params_sender, NULL);
		params_sender_started = 0;
		CHECK(1, "close oversized PARAMS connection without waiting for the remaining payload");
	}

	close(client18);
	client18 = -1;
	{
		enum { PARAMS_COUNT_OVER_LIMIT = 8193, FCGI_HEADER_SIZE = 8, FCGI_BEGIN_RECORD_SIZE = 16 };
		const size_t params_size = PARAMS_COUNT_OVER_LIMIT * 2;
		const size_t stream_size = FCGI_BEGIN_RECORD_SIZE + FCGI_HEADER_SIZE + params_size + 2 * FCGI_HEADER_SIZE;
		unsigned char *stream = calloc(1, stream_size);
		size_t terminator_pos = FCGI_BEGIN_RECORD_SIZE + FCGI_HEADER_SIZE + params_size;

		CHECK(stream != NULL, "allocate excessive PARAMS field-count fixture");
		if (!stream) goto done;
		stream[0] = 1;
		stream[1] = 1;
		stream[3] = 19;
		stream[5] = 8;
		stream[9] = FCGI_RESPONDER;
		stream[16] = 1;
		stream[17] = FCGI_PARAMS;
		stream[19] = 19;
		stream[20] = (params_size >> 8) & 0xff;
		stream[21] = params_size & 0xff;
		stream[terminator_pos] = 1;
		stream[terminator_pos + 1] = FCGI_PARAMS;
		stream[terminator_pos + 3] = 19;
		stream[terminator_pos + FCGI_HEADER_SIZE] = 1;
		stream[terminator_pos + FCGI_HEADER_SIZE + 1] = FCGI_STDIN;
		stream[terminator_pos + FCGI_HEADER_SIZE + 3] = 19;
		client18 = connect_from(&addr, "127.0.0.18");
		CHECK(client18 >= 0 && fcgi_accept_conn(req18) == 1, "accept application request exceeding PARAMS field-count limit");
		CHECK(send_all(client18, stream, stream_size), "send more than 8192 PARAMS fields in one legal record");
		CHECK(fcgi_read_request(req18) == 0, "reject request exceeding cumulative PARAMS field-count limit");
		fcgi_close(req18, 1, 0);
		close(client18);
		client18 = -1;
		free(stream);
	}

	{
		enum { PARAMS_RECORDS_OVER_LIMIT = 1025, FCGI_HEADER_SIZE = 8, FCGI_BEGIN_RECORD_SIZE = 16 };
		const size_t record_size = FCGI_HEADER_SIZE + 2;
		const size_t stream_size = FCGI_BEGIN_RECORD_SIZE + PARAMS_RECORDS_OVER_LIMIT * record_size
			+ 2 * FCGI_HEADER_SIZE;
		unsigned char *stream = calloc(1, stream_size);
		size_t terminator_pos = FCGI_BEGIN_RECORD_SIZE + PARAMS_RECORDS_OVER_LIMIT * record_size;

		CHECK(stream != NULL, "allocate excessive PARAMS record-count fixture");
		if (!stream) goto done;
		stream[0] = 1;
		stream[1] = 1;
		stream[3] = 20;
		stream[5] = 8;
		stream[9] = FCGI_RESPONDER;
		for (int i = 0; i < PARAMS_RECORDS_OVER_LIMIT; i++) {
			unsigned char *header = stream + FCGI_BEGIN_RECORD_SIZE + i * record_size;
			header[0] = 1;
			header[1] = FCGI_PARAMS;
			header[3] = 20;
			header[5] = 2;
		}
		stream[terminator_pos] = 1;
		stream[terminator_pos + 1] = FCGI_PARAMS;
		stream[terminator_pos + 3] = 20;
		stream[terminator_pos + FCGI_HEADER_SIZE] = 1;
		stream[terminator_pos + FCGI_HEADER_SIZE + 1] = FCGI_STDIN;
		stream[terminator_pos + FCGI_HEADER_SIZE + 3] = 20;
		client18 = connect_from(&addr, "127.0.0.18");
		CHECK(client18 >= 0 && fcgi_accept_conn(req18) == 1, "accept application request exceeding PARAMS record-count limit");
		CHECK(send_all(client18, stream, stream_size), "send 1025 legal nonempty PARAMS records");
		CHECK(fcgi_read_request(req18) == 0, "reject request exceeding PARAMS record-count limit");
		fcgi_close(req18, 1, 0);
		close(client18);
		client18 = -1;
		free(stream);
	}

	CHECK(fcgi_accept_transport(listener, &transport) == 0 && transport == NULL, "raw nonblocking accept reports EAGAIN without a transport");
	flags = fcntl(listener, F_GETFL, 0);
	CHECK(flags >= 0 && fcntl(listener, F_SETFL, flags & ~O_NONBLOCK) == 0, "temporarily make listener blocking");
	CHECK(fcgi_accept_transport(listener, &transport) == -1 && transport == NULL && errno == EINVAL, "raw accept rejects a blocking listener");
	CHECK(fcntl(listener, F_SETFL, flags) == 0, "restore listener nonblocking mode");
#if defined(__linux__) && defined(EHOSTUNREACH)
	client20 = connect_from(&addr, "127.0.0.20");
	CHECK(client20 >= 0, "connect raw transport client for transient accept network error");
	fcgi_test_set_accept_error_once(EHOSTUNREACH);
	CHECK(fcgi_accept_transport(listener, &transport) == 1 && transport != NULL,
		"raw accept retries a transient pending network error and accepts the queued client");
	if (transport) {
		fcgi_transport_close(transport);
		transport = NULL;
	}
	if (client20 >= 0) {
		close(client20);
		client20 = -1;
	}
#endif
	client21 = connect_from(&addr, "127.0.0.21");
	CHECK(client21 >= 0, "connect raw transport client for permanent accept error");
	fcgi_test_set_accept_error_once(EINVAL);
	CHECK(fcgi_accept_transport(listener, &transport) == -1 && transport == NULL && errno == EINVAL,
		"raw accept preserves permanent listener errors");
	CHECK(fcgi_accept_transport(listener, &transport) == 1 && transport != NULL,
		"listener remains usable after a permanent accept error is reported");
	if (transport) {
		fcgi_transport_close(transport);
		transport = NULL;
	}
	if (client21 >= 0) {
		close(client21);
		client21 = -1;
	}
#if defined(__linux__) && defined(EHOSTUNREACH)
	client22 = connect_from(&addr, "127.0.0.22");
	CHECK(client22 >= 0, "connect client for request-aware accept transient network error");
	fcgi_test_set_accept_error_once(EHOSTUNREACH);
	CHECK(fcgi_accept_conn(req20) == 1 && fcgi_request_fd(req20) >= 0,
		"request-aware nonblocking accept retries a transient pending network error");
	fcgi_close(req20, 1, 0);
	if (client22 >= 0) {
		close(client22);
		client22 = -1;
	}
#endif
	client23 = connect_from(&addr, "127.0.0.23");
	CHECK(client23 >= 0, "connect client for request-aware accept permanent error");
	fcgi_test_set_accept_error_once(EINVAL);
	CHECK(fcgi_accept_conn(req20) == -1 && errno == EINVAL,
		"request-aware nonblocking accept preserves permanent listener error");
	CHECK(fcgi_accept_conn(req20) == 1, "request-aware listener remains usable after a permanent accept error");
	fcgi_close(req20, 1, 0);
	if (client23 >= 0) {
		close(client23);
		client23 = -1;
	}
#if defined(__linux__) && defined(EHOSTUNREACH)
	client24 = connect_from(&addr, "127.0.0.24");
	CHECK(client24 >= 0 && send_all(client24, records, sizeof(records)),
		"queue a valid FastCGI request for the blocking accept path");
	fcgi_test_set_accept_error_once(EHOSTUNREACH);
	legacy_accept_fd = fcgi_accept_request(req21);
	CHECK(legacy_accept_fd >= 0 && legacy_accept_fd == fcgi_request_fd(req21),
		"legacy blocking accept retries a transient pending network error and parses the request");
	fcgi_close(req21, 1, 0);
	client25 = connect_from(&addr, "127.0.0.25");
	CHECK(client25 >= 0, "connect client for legacy blocking accept permanent error");
	fcgi_test_set_accept_error_once(EINVAL);
	CHECK(fcgi_accept_request(req21) == -1 && errno == EINVAL && fcgi_request_fd(req21) == -1,
		"legacy blocking accept propagates permanent error without processing a nonexistent fd");
	client26 = connect_from(&addr, "127.0.0.26");
	CHECK(client26 >= 0 && send_all(client26, records, sizeof(records)),
		"queue a valid request after a legacy permanent accept error");
	legacy_accept_fd = fcgi_accept_request(req21);
	CHECK(legacy_accept_fd >= 0 && legacy_accept_fd == fcgi_request_fd(req21),
		"legacy blocking listener remains usable after a permanent accept error");
	fcgi_close(req21, 1, 0);
	if (client24 >= 0) {
		close(client24);
		client24 = -1;
	}
	if (client25 >= 0) {
		close(client25);
		client25 = -1;
	}
	if (client26 >= 0) {
		close(client26);
		client26 = -1;
	}
#endif
	{
		const int recv_error_calls[] = {1, 2, 3};
		for (size_t i = 0; i < sizeof(recv_error_calls) / sizeof(recv_error_calls[0]); i++) {
			char client_ip[16];
			int client_fd;
			snprintf(client_ip, sizeof(client_ip), "127.0.0.%zu", 27 + i);
			client_fd = connect_from(&addr, client_ip);
			if (client_fd >= 0 && send_all(client_fd, padded_keepalive_records, sizeof(padded_keepalive_records))
				&& fcgi_accept_conn(req20) == 1 && fcgi_read_request(req20) == 1) {
				fcgi_test_set_recv_error_once(recv_error_calls[i], EINTR);
				CHECK(fcgi_request_skip_empty_stdin(req20) == 1,
					"empty STDIN peek/consume retries injected EINTR at recv call %d", recv_error_calls[i]);
			} else {
				CHECK(0, "prepare empty STDIN EINTR fixture for recv call %d", recv_error_calls[i]);
			}
			fcgi_close(req20, 1, 0);
			if (client_fd >= 0) {
				close(client_fd);
			}
		}
	}
	{
		const int reset_error_calls[] = {1, 2, 3};
		for (size_t i = 0; i < sizeof(reset_error_calls) / sizeof(reset_error_calls[0]); i++) {
			char client_ip[16];
			int client_fd;
			snprintf(client_ip, sizeof(client_ip), "127.0.0.%zu", 30 + i);
			client_fd = connect_from(&addr, client_ip);
			if (client_fd >= 0 && send_all(client_fd, padded_keepalive_records, sizeof(padded_keepalive_records))
				&& fcgi_accept_conn(req20) == 1 && fcgi_read_request(req20) == 1) {
				fcgi_test_set_recv_error_once(reset_error_calls[i], ECONNRESET);
				CHECK(fcgi_request_skip_empty_stdin(req20) == FCGI_REQUEST_SKIP_CLOSED,
					"empty STDIN probe reports peer reset at recv call %d as connection-local close", reset_error_calls[i]);
			} else {
				CHECK(0, "prepare empty STDIN reset fixture for recv call %d", reset_error_calls[i]);
			}
			fcgi_close(req20, 1, 0);
			if (client_fd >= 0) {
				close(client_fd);
			}
		}
	}
	{
		const unsigned char truncated_stdin_records[] = {
			1, 1, 0, 1, 0, 8, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
			1, 4, 0, 1, 0, 0, 0, 0,
			1, 5, 0, 1, 0, 5, 0, 0, 'x', 'y'
		};
		char body[5] = {0};
		int client_fd = connect_from(&addr, "127.0.0.33");
		CHECK(client_fd >= 0, "connect client for truncated STDIN payload");
		CHECK(client_fd >= 0 && send_all(client_fd, truncated_stdin_records, sizeof(truncated_stdin_records)),
			"send valid BEGIN/PARAMS and a truncated 5-byte STDIN record");
		if (client_fd >= 0) {
			shutdown(client_fd, SHUT_WR);
		}
		CHECK(fcgi_accept_conn(req20) == 1 && fcgi_read_request(req20) == 1,
			"parse request before reading its truncated STDIN payload");
		CHECK(fcgi_read(req20, body, sizeof(body)) == -1,
			"reject a short payload instead of exposing it as a successful body prefix");
		fcgi_close(req20, 0, 0);
		CHECK(fcgi_request_fd(req20) == -1,
			"truncated STDIN payload disables keepalive and closes the connection");
		if (client_fd >= 0) {
			close(client_fd);
		}
	}

	{
		const unsigned char truncated_stdin_padding_records[] = {
			1, 1, 0, 1, 0, 8, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
			1, 4, 0, 1, 0, 0, 0, 0,
			1, 5, 0, 1, 0, 2, 0, 0, 'a', 'b',
			1, 5, 0, 1, 0, 3, 4, 0, 'c', 'd', 'e', 0
		};
		char body[5] = {0};
		int client_fd = connect_from(&addr, "127.0.0.34");
		CHECK(client_fd >= 0, "connect client for truncated padding after multiple STDIN records");
		CHECK(client_fd >= 0 && send_all(client_fd, truncated_stdin_padding_records, sizeof(truncated_stdin_padding_records)),
			"send complete STDIN payload records but truncate the second record's padding");
		if (client_fd >= 0) {
			shutdown(client_fd, SHUT_WR);
		}
		CHECK(fcgi_accept_conn(req20) == 1 && fcgi_read_request(req20) == 1,
			"parse request before reading STDIN payload with truncated padding");
		CHECK(fcgi_read(req20, body, sizeof(body)) == sizeof(body) && memcmp(body, "abcde", sizeof(body)) == 0,
			"return the cumulative bytes already written when later STDIN padding is truncated");
		fcgi_close(req20, 0, 0);
		CHECK(fcgi_request_fd(req20) == -1,
			"truncated STDIN padding disables keepalive and closes the connection");
		if (client_fd >= 0) {
			close(client_fd);
		}
	}

	{
		const unsigned char padded_empty_stdin_keepalive_records[] = {
			1, 1, 0, 35, 0, 8, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0,
			1, 4, 0, 35, 0, 0, 0, 0,
			1, 5, 0, 35, 0, 2, 0, 0, 'A', 'B',
			1, 5, 0, 35, 0, 0, 3, 0, 0xa1, 0xa2, 0xa3,
			1, 1, 0, 36, 0, 8, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0,
			1, 4, 0, 36, 0, 0, 0, 0,
			1, 5, 0, 36, 0, 0, 0, 0
		};
		char body[4] = {0};
		int client_fd;
		fcgi_close(req8, 1, 0);
		if (client8 >= 0) {
			close(client8);
			client8 = -1;
		}
		client_fd = connect_from(&addr, "127.0.0.35");
		read_calls_before_padding = on_read_calls;
		CHECK(client_fd >= 0, "connect client for fcgi_read padded empty STDIN consumption");
		CHECK(client_fd >= 0 && send_all(client_fd, padded_empty_stdin_keepalive_records, sizeof(padded_empty_stdin_keepalive_records)),
			"send body, padded empty STDIN terminator, and next keepalive request");
		CHECK(fcgi_accept_conn(req8) == 1 && fcgi_read_request(req8) == 1,
			"parse first keepalive request before reading its body");
		CHECK(fcgi_read(req8, body, sizeof(body)) == 2 && memcmp(body, "AB", 2) == 0,
			"fcgi_read returns the body prefix and consumes padded empty STDIN terminator");
		CHECK(fcgi_read_request(req8) == 1,
			"parse the next keepalive request after fcgi_read consumed empty STDIN padding");
		CHECK(fcgi_request_skip_empty_stdin(req8) == 1,
			"consume the next request's empty STDIN terminator");
		CHECK(on_read_calls == read_calls_before_padding + 2,
			"both requests are dispatched after fcgi_read consumes empty STDIN padding");
		fcgi_close(req8, 1, 0);
		if (client_fd >= 0) {
			close(client_fd);
		}
	}

	{
		fcgi_transport *rejected_transport = NULL;
		int rejected_client = connect_from(&addr, "127.0.0.40");
		CHECK(rejected_client >= 0, "connect raw transport client from disallowed address");
		fcgi_set_allowed_clients("127.0.0.5,127.0.0.6");
		CHECK(fcgi_accept_transport(listener, &rejected_transport) == FCGI_ACCEPT_REJECTED
			&& rejected_transport == NULL,
			"raw accept reports one dropped allowlist peer so the listener owner can yield");
		if (rejected_client >= 0) {
			close(rejected_client);
		}
	}

	client5 = connect_from(&addr, "127.0.0.5");
	CHECK(client5 >= 0, "connect raw transport client for failed adoption");
	CHECK(fcgi_accept_transport(listener, &transport) == 1 && transport != NULL, "accept raw transport without creating a request");
	CHECK(fcgi_request_adopt_transport(req6, transport) == -1 && errno == EINVAL, "adopt rejects a request created for another listener");
	CHECK(fcgi_request_adopt_transport(req2, transport) == -1 && errno == EISCONN, "adopt rejects a request that already owns a connection");
	fcgi_transport_close(transport);
	transport = NULL;
	CHECK(req2_hooks.close_calls == 0, "closing an unadopted raw transport does not call a request close hook");

	client6 = connect_from(&addr, "127.0.0.6");
	CHECK(client6 >= 0, "connect raw transport client for successful adoption");
	CHECK(fcgi_accept_transport(listener, &transport) == 1 && transport != NULL, "accept second raw transport");
	CHECK(fcgi_request_adopt_transport(req5, transport) == 0, "adopt raw transport into a fresh request");
	transport = NULL;
	peer_ip = fcgi_get_client_ip(req5);
	CHECK(peer_ip && strcmp(peer_ip, "127.0.0.6") == 0, "adopt preserves raw transport peer address");
	CHECK(req5_hooks.accept_calls == 0 && req5_hooks.read_calls == 0 && req5_hooks.close_calls == 0, "adoption itself does not synthesize request events");
	fcgi_close(req5, 1, 0);
	CHECK(req5_hooks.close_calls == 1 && req5_hooks.wrong_request == 0, "adopted transport close is owned by its request hook");

	fcgi_close(req2, 1, 0);
	CHECK(req2_hooks.close_calls == 1 && req2_hooks.wrong_request == 0, "request-aware close hook receives its owning request and argument");
	CHECK(on_accept_calls == 1, "request-aware events leave legacy hooks for the first request unchanged");

done:
	if (transport) fcgi_transport_close(transport);
	if (params_sender_started) {
		if (req18) fcgi_close(req18, 1, 0);
		pthread_join(params_sender, NULL);
		params_sender_started = 0;
	}
	free(oversized_params_stream);
	if (req21) { fcgi_close(req21, 1, 1); fcgi_destroy_request(req21); }
	if (req20) { fcgi_close(req20, 1, 1); fcgi_destroy_request(req20); }
	if (req19) { fcgi_close(req19, 1, 1); fcgi_destroy_request(req19); }
	if (req18) { fcgi_close(req18, 1, 1); fcgi_destroy_request(req18); }
	if (req17) { fcgi_close(req17, 1, 1); fcgi_destroy_request(req17); }
	if (req16) { fcgi_close(req16, 1, 1); fcgi_destroy_request(req16); }
	if (req14) { fcgi_close(req14, 1, 1); fcgi_destroy_request(req14); }
	if (req13) { fcgi_close(req13, 1, 1); fcgi_destroy_request(req13); }
	if (req12) { fcgi_close(req12, 1, 1); fcgi_destroy_request(req12); }
	if (req11) { fcgi_close(req11, 1, 1); fcgi_destroy_request(req11); }
	if (req10) { fcgi_close(req10, 1, 1); fcgi_destroy_request(req10); }
	if (req9) { fcgi_close(req9, 1, 1); fcgi_destroy_request(req9); }
	if (req8) { fcgi_close(req8, 1, 1); fcgi_destroy_request(req8); }
	if (req7) { fcgi_close(req7, 1, 1); fcgi_destroy_request(req7); }
	if (req6) { fcgi_close(req6, 1, 1); fcgi_destroy_request(req6); }
	if (listener2 >= 0) close(listener2);
	if (req5) { fcgi_close(req5, 1, 1); fcgi_destroy_request(req5); }
	if (req4) { fcgi_close(req4, 1, 1); fcgi_destroy_request(req4); }
	if (req3) { fcgi_close(req3, 1, 1); fcgi_destroy_request(req3); }
	if (req2) { fcgi_close(req2, 1, 1); fcgi_destroy_request(req2); }
	if (req1) { fcgi_close(req1, 1, 1); fcgi_destroy_request(req1); }
	if (client26 >= 0) close(client26);
	if (client25 >= 0) close(client25);
	if (client24 >= 0) close(client24);
	if (client23 >= 0) close(client23);
	if (client22 >= 0) close(client22);
	if (client21 >= 0) close(client21);
	if (client20 >= 0) close(client20);
	if (client19 >= 0) close(client19);
	if (client18 >= 0) close(client18);
	if (client17 >= 0) close(client17);
	if (client16 >= 0) close(client16);
	if (client14 >= 0) close(client14);
	if (client13 >= 0) close(client13);
	if (client12 >= 0) close(client12);
	if (client11 >= 0) close(client11);
	if (client10 >= 0) close(client10);
	if (client9 >= 0) close(client9);
	if (client8 >= 0) close(client8);
	if (client7 >= 0) close(client7);
	if (client6 >= 0) close(client6);
	if (client5 >= 0) close(client5);
	if (client4 >= 0) close(client4);
	if (client3 >= 0) close(client3);
	if (client2 >= 0) close(client2);
	if (client1 >= 0) close(client1);
	if (listener >= 0) close(listener);
	fprintf(stderr, "\nchecks=%d fails=%d\n", checks, fails);
	return fails ? 1 : 0;
}
