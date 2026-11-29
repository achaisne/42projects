#ifndef TRACEROUTE_H
#define TRACEROUTE_H

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/time.h>
#include <netinet/in.h>

#define FT_MAX_HOPS 30
#define FT_PROBES_PER_HOP 3
#define FT_PACKET_SIZE 60
#define FT_BASE_PORT 33434
#define FT_TIMEOUT_MS 1000

#define FT_NAME_LEN 256

typedef struct s_config
{
    const char *target;
    char dest_ip[FT_NAME_LEN];
    struct sockaddr_in dest_addr;
    int max_hops;
    int probes;
    int timeout_ms;
    int base_port;
} t_config;

typedef struct s_probe
{
    bool received;
    bool finished;
    double rtt_ms;
    struct sockaddr_in responder;
} t_probe;

int run_traceroute(const t_config *cfg);

#endif
