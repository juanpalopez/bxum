// load NAME CONNECTIONS SECONDS METHOD PATH [JSON]: sends one request after another on each
// connection to 127.0.0.1:3000, with a thread for each, and prints requests/s and latencies.
// Exits 1 if anything but a 200 came back.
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
    struct sockaddr_in addr = {.sin_family = AF_INET, .sin_port = htons(3000), .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    int fd = socket(AF_INET, SOCK_STREAM, 0), on = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on);
    if (connect(fd, (void *)&addr, sizeof addr)) { atomic_fetch_add(&failed, 1); return 0; }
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

int main(int argc, char **argv) {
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
