// load NAME CONNECTIONS SECONDS METHOD PATH [JSON]: sends one request after another on each
// connection to 127.0.0.1:3000, with a thread for each, and prints requests/s and latencies.
// Exits 1 if anything but a 200 came back.
//
// load idle COUNT: opens COUNT WebSockets on /ws, sends a message on each and reads it back, says
// so, and keeps them open until it is killed.
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define BUCKETS 100000 // of 1 microsecond; the last one takes the rest

static char request[4096];
static size_t request_len;
static atomic_int stop;
static atomic_long done, failed, histogram[BUCKETS];

static long now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000000000L + t.tv_nsec;
}

static int connect_to_server(void) {
    struct sockaddr_in addr = {.sin_family = AF_INET, .sin_port = htons(3000), .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    int fd = socket(AF_INET, SOCK_STREAM, 0), on = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on);
    return connect(fd, (void *)&addr, sizeof addr) ? -1 : fd;
}

// Reads one response; answers whether it is a whole 200.
static int read_response(int fd) {
    char buf[8192];
    size_t len = 0;
    for (;;) {
        ssize_t n = read(fd, buf + len, sizeof buf - 1 - len);
        if (n <= 0) return 0;
        len += n;
        buf[len] = 0;
        char *end = strstr(buf, "\r\n\r\n");
        if (!end) continue;
        char *length = strcasestr(buf, "\r\ncontent-length:");
        if (!length || length > end || strncmp(buf, "HTTP/1.1 200", 12)) return 0;
        size_t total = (end + 4 - buf) + strtoul(length + 17, 0, 10);
        if (total > sizeof buf - 1) return 0;
        if (len >= total) return len == total;
    }
}

static void *run(void *unused) {
    (void)unused;
    int fd = connect_to_server();
    if (fd < 0) { atomic_fetch_add(&failed, 1); return 0; }
    long count = 0;
    while (!atomic_load_explicit(&stop, memory_order_relaxed)) {
        long start = now_ns();
        if (write(fd, request, request_len) != (ssize_t)request_len || !read_response(fd)) { atomic_fetch_add(&failed, 1); break; }
        long us = (now_ns() - start) / 1000;
        atomic_fetch_add_explicit(&histogram[us < BUCKETS ? us : BUCKETS - 1], 1, memory_order_relaxed);
        count++;
    }
    atomic_fetch_add(&done, count);
    close(fd);
    return 0;
}

static long percentile(long total, int p) {
    long seen = 0;
    for (int us = 0; us < BUCKETS; us++) if ((seen += histogram[us]) * 100 >= total * p) return us;
    return BUCKETS;
}

static int idle(int count) {
    static const char hello[] = "GET /ws HTTP/1.1\r\nhost: localhost\r\nconnection: upgrade\r\nupgrade: websocket\r\n"
                                "sec-websocket-version: 13\r\nsec-websocket-key: dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n";
    static const char message[] = "\x81\x82\0\0\0\0hi"; // masked with zeros
    int *fds = malloc(count * sizeof *fds);
    char buf[1024];
    for (int i = 0; i < count; i++) {
        fds[i] = connect_to_server();
        if (fds[i] < 0 || write(fds[i], hello, sizeof hello - 1) < 0) return perror("connect"), 1;
        ssize_t n = read(fds[i], buf, sizeof buf);
        if (n < 12 || strncmp(buf, "HTTP/1.1 101", 12)) return fprintf(stderr, "socket %d was not accepted\n", i), 1;
    }
    for (int i = 0; i < count; i++) if (write(fds[i], message, 8) != 8) return perror("write"), 1;
    for (int i = 0; i < count; i++) if (read(fds[i], buf, 4) != 4 || memcmp(buf, "\x81\2hi", 4)) return fprintf(stderr, "no echo on socket %d\n", i), 1;
    printf("%d WebSockets are open\n", count);
    fflush(stdout);
    pause();
    return 0;
}

int main(int argc, char **argv) {
    if (argc == 3 && !strcmp(argv[1], "idle")) return idle(atoi(argv[2]));
    if (argc < 6) return fprintf(stderr, "usage: load NAME CONNECTIONS SECONDS METHOD PATH [JSON]\n"), 2;
    int connections = atoi(argv[2]), seconds = atoi(argv[3]);
    const char *body = argc > 6 ? argv[6] : "";
    request_len = snprintf(request, sizeof request, "%s %s HTTP/1.1\r\nhost: localhost\r\n%s", argv[4], argv[5], *body ? "content-type: application/json\r\n" : "");
    request_len += snprintf(request + request_len, sizeof request - request_len, *body ? "content-length: %zu\r\n\r\n%s" : "\r\n", strlen(body), body);
    pthread_t threads[connections];
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 65536);
    long start = now_ns();
    for (int i = 0; i < connections; i++) pthread_create(&threads[i], &attr, run, 0);
    sleep(seconds);
    atomic_store(&stop, 1);
    for (int i = 0; i < connections; i++) pthread_join(threads[i], 0);
    double took = (now_ns() - start) / 1e9;
    printf("%-14s %5d connections %9.0f requests/s   p50 %5ld us   p99 %5ld us   %ld failed\n",
           argv[1], connections, done / took, percentile(done, 50), percentile(done, 99), (long)failed);
    return failed != 0;
}
