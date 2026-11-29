#include "probe.h"
#include "timing.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <netinet/udp.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

static int report_error(const char *msg)
{
    perror(msg);
    return -1;
}

/**
 * @return -1 on error 0 else
 */
static int compute_remaining(const struct timeval *sent_at, int timeout_ms, struct timeval *now, int *remaining)
{
    if (gettimeofday(now, NULL) != 0)
        return report_error("ft_traceroute: gettimeofday");
    *remaining = timeout_ms - (int)ft_elapsed_ms(sent_at, now);
    return 0;
}

/**
 * effectively received packet chunk
 * @return -1 error 0 time out 1 success 2 process interupted
 */
static int recv_packet(int recv_fd, int timeout_ms, struct sockaddr_in *responder, unsigned char *buffer, size_t buffer_len, ssize_t *out_len)
{
    int       ready;
    socklen_t addr_len;

    ready = ft_wait_fd(recv_fd, timeout_ms);
    if (ready == 0)
        return 0;
    if (ready < 0)
    {
        if (errno == EINTR)
            return 2;
        return report_error("ft_traceroute: select");
    }
    addr_len = sizeof(*responder);
    *out_len = recvfrom(recv_fd, buffer, buffer_len, 0, (struct sockaddr *)responder, &addr_len);
    if (*out_len < 0)
    {
        if (errno == EINTR)
            return 2;
        return report_error("ft_traceroute: recvfrom");
    }
    return 1;
}

/**
 * parse the response, verify its full, and set is_final
 * @return 0 continue 1 end
 */
static int parse_icmp(const unsigned char *buf, ssize_t len, uint16_t port, struct in_addr dest_addr, bool *is_final)
{
    const struct ip      *ip_hdr;
    const struct icmphdr *icmp_hdr;
    const struct ip      *inner_ip;
    size_t                offset;

    if (len < (ssize_t)sizeof(struct ip)) // packet not full
        return 0;
    ip_hdr = (const struct ip *)buf;
    offset = ip_hdr->ip_hl * 4;
    if (len < (ssize_t)(offset + sizeof(struct icmphdr))) // packet not full
        return 0;
    icmp_hdr = (const struct icmphdr *)(buf + offset);
    if (icmp_hdr->type != ICMP_TIME_EXCEEDED && icmp_hdr->type != ICMP_DEST_UNREACH) // Ignore packets unless they are TTL expired or destination unreachable
        return 0;
    offset += sizeof(struct icmphdr);
    if (len < (ssize_t)(offset + sizeof(struct ip))) // packet not full
        return 0;
    inner_ip = (const struct ip *)(buf + offset);
    if (inner_ip->ip_dst.s_addr != dest_addr.s_addr)
        return 0;
    if (inner_ip->ip_p != IPPROTO_UDP)
        return 0;
    offset += inner_ip->ip_hl * 4;
    if (len >= (ssize_t)(offset + sizeof(struct udphdr)))
    {
        const struct udphdr *inner_udp;

        inner_udp = (const struct udphdr *)(buf + offset);
        if (ntohs(inner_udp->uh_dport) != port) // this packet isnt for us
            return 0;
    }
    if (icmp_hdr->type == ICMP_DEST_UNREACH && icmp_hdr->code == ICMP_PORT_UNREACH) // since we sent to a random UDP port (that nobody is listening on), the host replies "Destination unreachable: Port unreachable."
    {
        if (is_final)
            *is_final = true;
    }
    return 1;
}

/**
 * send a packet with a max ttl
 */
int ft_send_probe(int send_fd, const struct sockaddr_in *dst, uint8_t ttl, uint16_t port, struct timeval *sent_at)
{
    struct sockaddr_in target;
    unsigned char      payload[FT_PACKET_SIZE];
    int                ttl_opt;

    target = *dst;
    target.sin_port = htons(port);
    ttl_opt = ttl;
    if (setsockopt(send_fd, IPPROTO_IP, IP_TTL, &ttl_opt, sizeof(ttl_opt)) < 0) // set ttl
        return (perror("ft_traceroute: setsockopt"), -1);
    memset(payload, 0x42, sizeof(payload));
    if (sendto(send_fd, payload, sizeof(payload), 0, (struct sockaddr *)&target, sizeof(target)) < 0) // send
        return (perror("ft_traceroute: sendto"), -1);
    if (gettimeofday(sent_at, NULL) != 0) // set time
        return (perror("ft_traceroute: gettimeofday"), -1);
    return 0;
}

/**
 * manage recv packet to track the response
 * @return -1 on error 1 on time out 0 else
 */
int ft_recv_probe(int recv_fd, uint16_t port, int timeout_ms, struct sockaddr_in *responder, double *rtt_ms, const struct timeval *sent_at, struct in_addr dest_addr, bool *is_final)
{
    unsigned char buffer[512];

    while (1)
    {
        struct timeval checkpoint;
        int             remaining;
        ssize_t         len;
        int             status;

        if (compute_remaining(sent_at, timeout_ms, &checkpoint, &remaining) != 0)
            return -1;
        if (remaining <= 0)
            return 1;
        status = recv_packet(recv_fd, remaining, responder, buffer, sizeof(buffer), &len); // most will not be for me... but i track it
        if (status == 0)
            return 1;
        if (status == 2)
            continue;
        if (status < 0)
            return -1;
        if (!parse_icmp(buffer, len, port, dest_addr, is_final))
            continue;
        if (compute_remaining(sent_at, timeout_ms, &checkpoint, &remaining) != 0)
            return -1;
        *rtt_ms = ft_elapsed_ms(sent_at, &checkpoint);
        return 0;
    }
}
