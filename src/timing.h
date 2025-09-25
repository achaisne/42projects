#ifndef TIMING_H
#define TIMING_H

#include <sys/time.h>

double ft_elapsed_ms(const struct timeval *start, const struct timeval *end);
int ft_wait_fd(int fd, int timeout_ms);

#endif
