#ifndef BIGNUM_H
#define BIGNUM_H

#include <math.h>
#include <stdint.h>
#include <stdio.h>

#define BASE 256

typedef struct {
    uint8_t *num;
    size_t size;
    size_t capacity;
} BIGNUM;

static inline double my_log(double x, uint32_t base) { return log(x) / log(base); }	

static inline double log_10(double x) { return my_log(x,10); }

static inline size_t get_digits(size_t len, size_t base) { return (size_t)(ceil(len / log_10(256))); }

int init_bn(BIGNUM *bn);

int bn_from_string(BIGNUM *bn, const char *n);

#endif
