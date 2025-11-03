#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define MAX_PACKET 512
#define DOMAIN_COUNT 8
#define QTYPE_COUNT 8
#define BATCH_SIZE  64
#define SAFE_BASE_COUNT 100
#define PREFIX_COUNT 14

static const char *safe_base_domains[SAFE_BASE_COUNT] = {
    "google.com","youtube.com","facebook.com","x.com","twitter.com","instagram.com",
    "whatsapp.com","linkedin.com","reddit.com","tiktok.com","snapchat.com","telegram.org",
    "github.com","gitlab.com","bitbucket.org","microsoft.com","apple.com","icloud.com",
    "amazon.com","aws.amazon.com","netflix.com","hulu.com","spotify.com","soundcloud.com",
    "openai.com","chat.openai.com","anthropic.com","claude.ai","deepmind.com","huggingface.co",
    "stability.ai","pytorch.org","tensorflow.org","mozilla.org","cloudflare.com","vercel.com",
    "vultr.com","digitalocean.com","linode.com","hetzner.com","oracle.com","hp.com","dell.com",
    "ibm.com","intel.com","nvidia.com","amd.com","adobe.com","stackoverflow.com","wikipedia.org",
    "bbc.com","cnn.com","nytimes.com","reuters.com","theguardian.com","bloomberg.com",
    "forbes.com","wired.com","techcrunch.com","arstechnica.com","medium.com","quora.com",
    "coursera.org","udemy.com","edx.org","khanacademy.org","mit.edu","harvard.edu",
    "stanford.edu","caltech.edu","ox.ac.uk","cam.ac.uk","nature.com","sciencedirect.com",
    "researchgate.net","ieee.org","who.int","un.org","nasa.gov","esa.int","weather.com",
    "accuweather.com","booking.com","tripadvisor.com","airbnb.com","expedia.com","paypal.com",
    "stripe.com","squareup.com","digikala.com","varzesh3.com","icann.org","ietf.org",
    "ripe.net","arin.net","apnic.net","lacnic.net","afrinic.net"
};

static const char *prefixes[PREFIX_COUNT] = {
    "cdn","api","img","srv","auth","data","core","mail",
    "ns","edge","proxy","gw","cache","cloud"
};

static void generate_hybrid_domain(char *out, size_t out_size)
{
    // random prefix
    const char *prefix = prefixes[rand() % PREFIX_COUNT];
    // random 4-5 digit hex suffix
    unsigned int suffix = rand() & 0xFFFFF;
    // random base domain
    const char *base = safe_base_domains[rand() % SAFE_BASE_COUNT];

    snprintf(out, out_size, "%s-%05x.%s", prefix, suffix, base);
}

static const uint16_t qtypes[QTYPE_COUNT] = {
    1, 28, 12, 15, 16, 2, 5, 6
};

typedef struct {
    int id;
    struct sockaddr_in server;
    uint64_t packets_sent;
    int sock;
} worker_t;

static volatile int stop = 0;

static size_t build_dns_query(uint8_t *buf, const char *name, uint16_t qtype, uint16_t id) {
    memset(buf, 0, MAX_PACKET);
    buf[0] = id >> 8;
    buf[1] = id & 0xFF;
    buf[2] = 1;   // recursion desired
    buf[5] = 1;   // QDCOUNT = 1
    size_t offset = 12;
    const char *p = name;
    while (*p) {
        const char *dot = strchr(p, '.');
        size_t len = dot ? (size_t)(dot - p) : strlen(p);
        buf[offset++] = (uint8_t)len;
        memcpy(buf + offset, p, len);
        offset += len;
        if (!dot) break;
        p = dot + 1;
    }
    buf[offset++] = 0;
    buf[offset++] = qtype >> 8;
    buf[offset++] = qtype & 0xFF;
    buf[offset++] = 0; buf[offset++] = 1;  // class IN
    return offset;
}

static void *worker_main(void *arg) {
    worker_t *w = (worker_t *)arg;

    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(w->id % sysconf(_SC_NPROCESSORS_ONLN), &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);

    w->sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (w->sock < 0) { perror("socket"); return NULL; }

    int opt = 1;
    setsockopt(w->sock, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));
    int bufsize = 8*1024*1024;
    setsockopt(w->sock, SOL_SOCKET, SO_SNDBUF, &bufsize, sizeof(bufsize));

    struct mmsghdr msgs[BATCH_SIZE];
    struct iovec iovecs[BATCH_SIZE];
    uint8_t buffers[BATCH_SIZE][MAX_PACKET];

    memset(msgs, 0, sizeof(msgs));

    for (int i = 0; i < BATCH_SIZE; i++) {
        iovecs[i].iov_base = buffers[i];
        iovecs[i].iov_len  = 0;
        msgs[i].msg_hdr.msg_iov = &iovecs[i];
        msgs[i].msg_hdr.msg_iovlen = 1;
        msgs[i].msg_hdr.msg_name = &w->server;
        msgs[i].msg_hdr.msg_namelen = sizeof(w->server);
    }

    srand(time(NULL) ^ w->id);

    while (!stop) {
        for (int i = 0; i < BATCH_SIZE; i++) {
            char domain_buf[256];
            generate_hybrid_domain(domain_buf, sizeof(domain_buf));
            const char *domain = domain_buf;
            uint16_t qt = qtypes[rand() % QTYPE_COUNT];
            uint16_t id = rand() & 0xFFFF;
            iovecs[i].iov_len = build_dns_query(buffers[i], domain, qt, id);
        }
        int sent = sendmmsg(w->sock, msgs, BATCH_SIZE, 0);
        if (sent > 0)
            w->packets_sent += sent;
    }

    close(w->sock);
    return NULL;
}

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <server_ip> <threads> <duration_sec>\n", argv[0]);
        return 1;
    }

    const char *server_ip = argv[1];
    int threads = atoi(argv[2]);
    int duration = atoi(argv[3]);

    printf("[>] ---------------------------------------------------------------------------------- [<] \n");
    printf("[>] Starting HdnsBenchmarkV2 to %s with %d threads for %ds...\n",
           server_ip, threads, duration);

    worker_t *ws = calloc(threads, sizeof(worker_t));
    pthread_t *tids = calloc(threads, sizeof(pthread_t));

    for (int i = 0; i < threads; i++) {
        ws[i].id = i;
        ws[i].server.sin_family = AF_INET;
        ws[i].server.sin_port = htons(53);
        inet_pton(AF_INET, server_ip, &ws[i].server.sin_addr);
        pthread_create(&tids[i], NULL, worker_main, &ws[i]);
    }

    sleep(duration);
    stop = 1;

    for (int i = 0; i < threads; i++)
        pthread_join(tids[i], NULL);

    uint64_t total = 0;
    for (int i = 0; i < threads; i++)
        total += ws[i].packets_sent;

    printf("[>] Threads            : %d\n", threads);
    printf("[>] Total queries sent : %lu\n", total);
    printf("[>] Avg rate           : %.2f query/sec\n", total / (double)duration);
    printf("[>] ---------------------------------------------------------------------------------- [<]\n");

    free(ws);
    free(tids);
    return 0;
}
