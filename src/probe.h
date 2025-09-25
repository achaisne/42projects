#ifndef PROBE_H
#define PROBE_H

#include "traceroute.h"

int ft_send_probe(int send_fd, const struct sockaddr_in *dst, uint8_t ttl, uint16_t port, struct timeval *sent_at);
int ft_recv_probe(int recv_fd, uint16_t port, int timeout_ms, struct sockaddr_in *responder, double *rtt_ms, const struct timeval *sent_at, struct in_addr dest_addr, bool *is_final);

#endif
