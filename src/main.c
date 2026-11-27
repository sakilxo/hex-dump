#include "../include/hexdump.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <unistd.h>
#include <errno.h>

#define _POSIX_C_SOURCE 200809L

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

    
}