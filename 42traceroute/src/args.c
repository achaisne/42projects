#include "args.h"

#include <stdio.h>
#include <string.h>

static void print_usage(const char *prog)
{
    fprintf(stderr, "Usage: %s [--help] host\n", prog);
}

static void print_help(const char *prog)
{
    printf("Usage: %s host\n", prog);
    printf("Options:\n");
    printf("  --help        Show this help message\n");
}

int parse_args(int argc, char **argv, t_config *cfg)
{
    if (argc < 2)
    {
        print_usage(argv[0]);
        return -1;
    }
    if (strcmp(argv[1], "--help") == 0)
    {
        print_help(argv[0]);
        return 1;
    }
    cfg->target = argv[1];
    cfg->max_hops = FT_MAX_HOPS;
    cfg->probes = FT_PROBES_PER_HOP;
    cfg->timeout_ms = FT_TIMEOUT_MS;
    cfg->base_port = FT_BASE_PORT;
    return 0;
}
