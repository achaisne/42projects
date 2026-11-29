#include "traceroute.h"
#include "output.h"
#include "probe.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/**
 * open the socker to send packer
 */
static int open_send_socket()
{
    int fd;

    fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (fd < 0)
        perror("ft_traceroute: socket");
    return fd;
}

/**
 * open the socker to receive packer
 */
static int open_recv_socket()
{
    int fd;

    fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (fd < 0)
        perror("ft_traceroute: socket");
    return fd;
}

/**
 * @return a port derived from ttl
 */
static uint16_t port_for_probe(const t_config *cfg, int ttl, int probe)
{
    return (uint16_t)(cfg->base_port + (ttl - 1) * cfg->probes + probe);
}

/**
 * @param cfg: Pointer to a configuration struct (likely holding destination info, timeouts, etc.).
 * @param ttl: The Time-To-Live value for the probe packet (used in traceroute-like tools).
 * @param probe_idx: Index of the probe (if multiple probes are sent per hop).
 * @param send_fd: File descriptor used for sending packets.
 * @param recv_fd: File descriptor used for receiving packets.
 * @param last_ip: String buffer to hold the last hop’s IP address.
 * @param reached: Output flag (set to 1 if the destination is reached).
 */
static int process_probe(const t_config *cfg, int ttl, int probe_idx, int send_fd, int recv_fd, char *last_ip, int *reached)
{
    struct timeval sent_at;       // Stores the timestamp when the probe was sent (for calculating round-trip time).
    struct sockaddr_in responder; // Stores the address of the machine that responded.
    t_probe probe;                // A struct (t_probe) to store results of this probe attempt.
    double rtt;                   // Round-trip time measured in milliseconds.
    bool is_final;                // Flag to indicate whether this response is from the final destination.
    int status;                   // Return code from the receive function.
    uint16_t port;                // Port number used for this probe.

    memset(&probe, 0, sizeof(probe));
    port = port_for_probe(cfg, ttl, probe_idx);
    if (ft_send_probe(send_fd, &cfg->dest_addr, (uint8_t)ttl, port, &sent_at) != 0)
        return -1;
    is_final = false;
    status = ft_recv_probe(recv_fd, port, cfg->timeout_ms, &responder, &rtt, &sent_at, cfg->dest_addr.sin_addr, &is_final);
    if (status == 0)
    {
        probe.received = true;
        probe.finished = is_final;
        probe.rtt_ms = rtt;
        probe.responder = responder;
        ft_print_hop_result(&probe, last_ip, FT_NAME_LEN);
        if (is_final)
            *reached = 1;
        return 0;
    }
    if (status == 1)
    {
        ft_print_timeout();
        return 0;
    }
    return -1;
}

/**
 * process one hop
 * @param cfg pointer on the t_config struct representing the traceroute config
 * @param ttl time to live (number of router it should reach)
 * @param send_fd file descriptor for the socket output
 * @param recv_fd file descriptor for the socket input
 * @param reached is the router reached
 * @return -1 on error 0 else
 */
static int process_hop(const t_config *cfg, int ttl, int send_fd, int recv_fd, int *reached)
{
    int probe_idx;
    char last_ip[FT_NAME_LEN];

    memset(last_ip, 0, sizeof(last_ip));
    *reached = 0;
    ft_print_hop_start(ttl);
    for (probe_idx = 0; probe_idx < cfg->probes; ++probe_idx)
    {
        if (process_probe(cfg, ttl, probe_idx, send_fd, recv_fd, last_ip, reached) != 0)
            return -1;
    }
    printf("\n");
    return 0;
}

/**
 * close the sockets used by traceroute
 */
static void close_sockets(int send_fd, int recv_fd)
{
    if (send_fd >= 0)
        close(send_fd);
    if (recv_fd >= 0)
        close(recv_fd);
}

/**
 * traceroute entry function
 */
int run_traceroute(const t_config *cfg)
{
    int send_fd = open_send_socket();
    int recv_fd = open_recv_socket();
    if (send_fd < 0 || recv_fd < 0)
        return (close_sockets(send_fd, recv_fd), -1);
    for (int ttl = 1; ttl <= cfg->max_hops; ++ttl)
    {
        int reached;
        if (process_hop(cfg, ttl, send_fd, recv_fd, &reached) != 0)
            return (close_sockets(send_fd, recv_fd), -1);
        if (reached)
            break;
    }
    close_sockets(send_fd, recv_fd);
    return 0;
}
