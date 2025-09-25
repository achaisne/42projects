#pragma once

#include "ft_traceroute.h"

void ft_print_header(const t_config *cfg);
void ft_print_hop_start(int hop);
void ft_print_hop_result(const t_probe *probe, char *last_ip, size_t len);
void ft_print_timeout(void);