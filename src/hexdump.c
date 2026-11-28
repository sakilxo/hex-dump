#define _POSIX_C_SOURCE 200809L

#include "../include/hexdump.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>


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

static void print_line(FILE *out, size_t offset, const unsigned char *buf, size_t n, const hd_options *opt) {
    fprintf(out, "%08zx: ", offset);

    for (size_t i = 0; i < opt -> cols; i++) {
        if (i < n)
            fprintf(out, "%02x", buf[i]);
        else
            fputs(" ", out);
        if ((i + 1) % opt -> group == 0)
            fputc(' ', out);
    }

    fputc(' ', out);
    for (size_t i = 0; i < n; i++)
        fputc(isprint(buf[i]) ? buf[i] : '.', out); fputc('\n', out);
}

int hd_dump(FILE *in, FILE *out, const hd_options *opt) {
    unsigned char buf[HD_MAX_COLS];
    unsigned char prev[HD_MAX_COLS];
    size_t offset = opt -> skip;
    size_t remaining = opt -> limit;
    bool have_prev = false;
    bool in_star = false;


    if (opt -> cols == 0 || opt -> cols > HD_MAX_COLS || opt -> group == 0) 
        return -1;
    
    if (skip_input(in, opt -> skip) != 0)
        return -1;

    for (;;) {
        size_t want = opt -> cols;
        if (opt -> has_limit) {
            if (remaining == 0)
                break;
            if (remaining < want)
                want = remaining;
        }

        size_t n = fread(buf, 1, want, in);

        if (n == 0) 
            break;
        if (opt -> has_limit)
            remaining -= n;
            
        if (opt -> squeeze && have_prev && n == opt -> cols && memcmp(buf, prev, n) == 0) {
            if (!in_star) {
                fputs("*\n", out);
                in_star = true;
            }
        } else {
            in_star = false;
            print_line(out, offset, buf, n, opt);

            if (n == opt -> cols) {
                memcpy(prev, buf, n);
                have_prev = true;
            } else {
                have_prev = false;
            }
        }

        offset += n;

    }

    if (ferror(in) || ferror(out))
        return -1;
    return 0;
}

static int hex_val(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

int hd_reverse(FILE *in, FILE *out) {
    char *line = NULL;
    size_t cap = 0;

    while (getline(&line, &cap, in) != -1) {
        char *p = strchr(line, ':');
        if (!p)
            continue;
        p++;

        for (;;) {
            if (*p == ' ')
                p++;
            int hi = hex_val((unsigned char)p[0]);
            int lo = (hi >= 0) ? hex_val((unsigned char)p[1]) : -1;

            if (hi < 0 || lo < 0)
                break;

            fputc((hi << 4) | lo, out);
            p +=2;
        }
    }

    free(line);
    if (ferror(in) || ferror(out))
        return -1;
    return 0;
}