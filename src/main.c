#define _POSIX_C_SOURCE 200809L

#include "../include/hexdump.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <unistd.h>
#include <errno.h>


static void usage(FILE *to, const char *prog) {
    fprintf(to,
            "usage: %s [options] [file]\n"
            "\n"
            "print a hex + ASCII dump of FILE (or stdin if omitted or \"-\").\n"
            "\n"
            "options:\n"
            "  -n LEN    dump only LEN bytes\n"
            "  -s OFF    skip OFF bytes from the start of input\n"
            "  -c COLS   bytes per line (1-%d, default 16)\n"
            "  -g SIZE   bytes per group (default 2)\n"
            "  -v        do not collapse repeated lines into \"*\"\n"
            "  -r        reverse: convert a hex dump back into binary\n"
            "  -h        show this help\n",
            prog, HD_MAX_COLS);
}

static int parse_size(const char *s, size_t *out) {
    char *end;

    if (*s == '\0' || *s == '-')
        return -1;
    errno = 0;

    unsigned long long v = strtoull(s, &end, 0);
    if (errno != 0 || *end != '\0')
        return -1;

    *out = (size_t)v;
    return 0;
}

int main(int argc, char **argv) {
    const char *prog = argv[0];
    hd_options opt = hd_defualt_options();
    bool reverse = false;
    int c;

    while ((c = getopt(argc, argv, "n:s:c:g:vrh")) != -1) {
        switch (c) {
        case 'n':
            if (parse_size(optarg, &opt.limit) != 0) {
                fprintf(stderr, "%s: invalid length '%s' \n", prog, optarg);
                return 2;
            }
            opt.has_limit = true;
            break;
        
        case 's':
            if (parse_size(optarg, &opt.skip) != 0) {
                fprintf(stderr, "%s: invalid offset '%s' \n", prog, optarg);
                return 2;
            }
            break;

        case 'c':
            if (parse_size(optarg, &opt.cols) != 0 || opt.cols == 0 || opt.cols > HD_MAX_COLS) {
                fprintf(stderr, "%s: columns must be 1-%d \n", prog, HD_MAX_COLS);
                return 2;
            }
            break;

        case 'g':
            if (parse_size(optarg, &opt.group) != 0 || opt.group == 0) {
                fprintf(stderr, "%s: group size must be >= 1 \n", prog);
                return 2;
            }
            break;
        
        case 'v':
            opt.squeeze = false;
            break;
        
        case 'r':
            reverse = true;
            break;

        case 'h':
            usage(stdout, prog);
            return 0;

        default:
            usage(stderr, prog);
            return 2;
        }
    }

    if (argc - optind > 1) {
        usage(stderr, prog);
        return 2;
    }

    FILE *in = stdin;
    const char *path = (optind < argc) ? argv[optind] : NULL;

    if (path && strcmp(path, "-") != 0) {
        in = fopen(path, "rb");
        if (!in) {
            fprintf(stderr, "%s: %s: %s \n", prog, path, strerror(errno));
            return 1;
        }
    }

    int rc = reverse ? hd_reverse(in, stdout) : hd_dump(in, stdout, &opt);
    
    if (in != stdin)
        fclose(in);
    if (fflush(stdout) != 0)
        rc = -1;

    if (rc != 0) {
        fprintf(stderr, "%s: I/O error \n", prog);
        return 1;
    }
    return 0;
}