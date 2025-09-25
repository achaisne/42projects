#include "ft_traceroute.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>

/**
 * get ipv4 adress depending on the arg1 of the program
 * @return -1 on error 0 on success
 */
int set_target_ipv4(t_config *cfg)
{
    struct addrinfo hints;
    struct addrinfo *res;
    int ret;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;                          // ipv4
    hints.ai_socktype = SOCK_DGRAM;                     // udp used by traceroute
    ret = getaddrinfo(cfg->target, NULL, &hints, &res); // resolve ip
    if (ret != 0)
        return (fprintf(stderr, "ft_traceroute: %s: %s\n", cfg->target, gai_strerror(ret)), -1);
    cfg->dest_addr = *(struct sockaddr_in *)res->ai_addr;
    cfg->dest_addr.sin_port = 0;
    if (!inet_ntop(AF_INET, &cfg->dest_addr.sin_addr, cfg->dest_ip, sizeof(cfg->dest_ip)))
    {
        fprintf(stderr, "ft_traceroute: failed to format IP address\n");
        freeaddrinfo(res);
        return (-1);
    }
    freeaddrinfo(res);
    return 0;
}
