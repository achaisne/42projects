#include "timing.h"

#include <sys/select.h>
#include <unistd.h>

static long to_micro(long sec, long usec)
{
    return sec * 1000000L + usec;
}

double ft_elapsed_ms(const struct timeval *start, const struct timeval *end)
{
    long sec;
    long usec;

    sec = end->tv_sec - start->tv_sec;
    usec = end->tv_usec - start->tv_usec;
    if (usec < 0)
    {
        usec += 1000000L;
        --sec;
    }
    if (sec < 0)
        return 0.0;
    return (double)to_micro(sec, usec) / 1000.0;
}

/**
 * @return -1 on error 0 on time out 1 success
 */
int ft_wait_fd(int fd, int timeout_ms)
{
    fd_set          set;
    struct timeval  tv;
    int             ret;

    FD_ZERO(&set);
    FD_SET(fd, &set);
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;
    ret = select(fd + 1, &set, NULL, NULL, timeout_ms >= 0 ? &tv : NULL);
    if (ret < 0)
        return -1;
    if (ret == 0)
        return 0;
    return FD_ISSET(fd, &set) ? 1 : 0;
}
