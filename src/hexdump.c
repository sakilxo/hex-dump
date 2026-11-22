#include "../include/hexdump.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define _POSIX_C_SOURCE 200809L

hd_options hd_defualt_options(void) {
    hd_options opt = {
        .cols = 16,
        .group = 2,
        .skip = 0,
        .limit = 0,
        .has_limit = false,
        .squeeze = true,
    };

    return opt;
}

static int skip_input(FILE *in, size_t n) {
    if (n == 0)
        return 0;

    if (fseek(in, (long)n, SEEK_CUR) == 0)
        return 0;
    clearerr(in);

    while (n > 0) {
        if (getc(in) == EOF)
            break;
        n--;
    }
    
    return ferror(in) ? -1 : 0;
}