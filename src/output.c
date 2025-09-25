#include "output.h"

#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>

/**
 * sockaddr_in to string
 */
void ft_format_ip(char *buf, size_t len, const struct sockaddr_in *addr)
{
    if (!inet_ntop(AF_INET, &addr->sin_addr, buf, len))
        snprintf(buf, len, "?");
}

/**
 * print the traceroute header
 */
void ft_print_header(const t_config *cfg)
{
    printf("ft_traceroute to %s (%s), %d hops max, %d byte packets\n",
           cfg->target,
           cfg->dest_ip,
           cfg->max_hops,
           FT_PACKET_SIZE);
}

/**
 * print the ttl
 */
void ft_print_hop_start(int hop)
{
    printf("%2d  ", hop);
}

/**
 * set and print last ip
 */
void ft_print_hop_result(const t_probe *probe, char *last_ip, size_t len)
{
    char ip[FT_NAME_LEN];

    if (!probe->received)
        return;
    ft_format_ip(ip, sizeof(ip), &probe->responder);
    if (len > 0 && strncmp(last_ip, ip, len) != 0)
    {
        printf("%s (%s)  ", ip, ip);
        strncpy(last_ip, ip, len);
        if (len)
            last_ip[len - 1] = '\0';
    }
    printf("%.3f ms  ", probe->rtt_ms);
}

/**
 * print time out insight
 */
void ft_print_timeout(void)
{
    printf("*  ");
}
