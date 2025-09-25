#ifndef FT_TRACEROUTE_H
#define FT_TRACEROUTE_H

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
    const char *target;           // string target (ip or hostname)
    char dest_ip[FT_NAME_LEN];    // target ip string like 93.184.216.34
    struct sockaddr_in dest_addr; // target adrr on the struct sockaddr_in form
    int max_hops;                 // The maximum number of hops (routers) to try before giving up.
    int probes;                   // For each TTL, traceroute usually sends multiple packets (e.g. 3) to get more reliable round-trip time measurements. This controls that count.
    int timeout_ms;               // Timeout in milliseconds for waiting for a response
    int base_port;                // The starting UDP port number for the probes.
} t_config;

typedef struct s_probe
{
    bool received;                // true if we got a reply
    bool finished;                // true if destination was reached
    double rtt_ms;                // round-trip time in milliseconds
    struct sockaddr_in responder; // IP address of the responder
} t_probe;

int run_traceroute(const t_config *cfg);

void ft_format_ip(char *buf, size_t len, const struct sockaddr_in *addr);
double ft_elapsed_ms(const struct timeval *start, const struct timeval *end);
int ft_wait_fd(int fd, int timeout_ms);

int ft_send_probe(int send_fd, const struct sockaddr_in *dst, uint8_t ttl, uint16_t port, struct timeval *sent_at);
int ft_recv_probe(int recv_fd, uint16_t port, int timeout_ms, struct sockaddr_in *responder, double *rtt_ms, const struct timeval *sent_at, struct in_addr dest_addr, bool *is_final);

#endif
