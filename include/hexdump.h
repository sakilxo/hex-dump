#ifndef HEXDUMP_H
#define HEXDUMP_H

#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>

#define HD_MAX_COLS 256

typedef struct {
    size_t cols;        // bytes per o/p line
    size_t group;       // bytes per space separated group
    size_t skip;        // bytes to skip fom the start of i/p
    size_t limit;       // max bytes to dump 
    bool has_limit;     
    bool squeeze;      
} hd_options;

hd_options hd_defualt_options(void);

int hd_dump(FILE *in, FILE *out, const hd_options *opt);

int hd_reverse(FILE *in, FILE *out);

#endif