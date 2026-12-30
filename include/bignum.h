#ifndef BIGNUM_H
#define BIGNUM_H

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

#define BASE 256

typedef struct {
    uint8_t *num;
    size_t size;
    size_t capacity;
    bool positive;
} BIGNUM;

static inline double my_log(double x, uint32_t base) { return log(x) / log(base); }	

static inline double log_10(double x) { return my_log(x,10); }

int init_bn(BIGNUM *bn);

BIGNUM *init_bn_from_string(char* n, size_t base);

void free_bn(BIGNUM *bn);

int bn_from_string(BIGNUM *bn, const char *n, size_t base);

char *bn_to_string(BIGNUM *bn);

int bn_cmp(BIGNUM *bn1, BIGNUM *bn2);

bool bn_equal(BIGNUM *bn1, BIGNUM *bn2);

bool bn_g(BIGNUM *bn1, BIGNUM *bn2);

bool bn_ge(BIGNUM *bn1, BIGNUM *bn2);

bool bn_l(BIGNUM *bn1, BIGNUM *bn2);

bool bn_le(BIGNUM *bn1, BIGNUM *bn2);

int bn_add(BIGNUM *res, BIGNUM *bn1, BIGNUM *bn2);

int bn_sub(BIGNUM *res, BIGNUM *bn1, BIGNUM *bn2);

int bn_mul(BIGNUM *res, BIGNUM *bn1, BIGNUM *bn2);

#endif
