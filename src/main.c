#include "ft_traceroute.h"
#include "args.h"
#include "resolve.h"
#include "output.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    t_config cfg;
    int status;

    status = parse_args(argc, argv, &cfg);
    if (status != 0)
        return status > 0 ? 0 : EXIT_FAILURE;
    if (set_target_ipv4(&cfg) != 0)
        return EXIT_FAILURE;
    ft_print_header(&cfg);
    if (run_traceroute(&cfg) != 0)
        return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
