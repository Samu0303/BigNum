#include "bignum.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static const size_t init_capacity = 32;

int init_bn(BIGNUM *bn) {
    
    if (!bn) goto error;
    
    bn->size = 0;
    bn->capacity = init_capacity;
    bn->num = calloc(bn->capacity,sizeof(uint8_t));

    return 0;

    error:
    return -1;
}

int resize(uint8_t **ptr, size_t size) {

    void *tmp = realloc(*ptr, size);

    if (!tmp) return -1;

    *ptr = tmp;
    return 0;
}

int resize_bn(BIGNUM *bn, size_t new_size) {

    if (!bn) goto error;

    size_t capacity = bn->capacity;

    // grows (double)
    if (new_size > bn->capacity)
        capacity = new_size << 1;
    // shrink (half)
    if (new_size <= (bn->capacity >> 2))
        capacity >>= 1;
    // resize buffer iff necessary
    if (capacity != bn->capacity) {
        if (resize(&bn->num, capacity)) goto error;
        bn->capacity = capacity;
    }
    bn->size = new_size;
    return 0;

    error:
    return -1;
}

int bn_add_number(BIGNUM *bn, const uint8_t n) {

    if (!bn) goto error;

    uint8_t carry = n;

    for (size_t i = 0; i < bn->size && carry; i++) {

        uint16_t sum = bn->num[i] + carry;

        bn->num[i] = sum % BASE;
        carry = sum / BASE;
        
    }
    if (carry) {
        if (resize_bn(bn, bn->size+1)) goto error;
        bn->num[bn->size - 1] = carry;
    }
    return 0;

    error:
    return -1;
}

int bn_mul_number(BIGNUM *bn, const uint8_t n) {

    if (!bn) goto error;

    uint8_t carry = 0;

    for (size_t i = 0; i < bn->size; i++) {
    
        uint16_t prod = bn->num[i] * n + carry;
    
        bn->num[i] = prod % BASE;
        carry = prod / BASE;
    }
    if (carry) {
        if (resize_bn(bn, bn->size + 1)) goto error;
        bn->num[bn->size - 1] = carry;
    }
    return 0;

    error:
    return -1;
}

int bn_from_string(BIGNUM *bn, const char *n) {

    if (!bn || !n) goto error;
    if (resize_bn(bn, 1)) goto error;

    size_t n_len = strlen(n);
    memset(bn->num, 0, bn->size);

    for (size_t i = 0; i < n_len; i++) {
        
        if (n[i] < '0' || n[i] > '9') goto error;

        if (bn_mul_number(bn, 10)) goto error;
        if (bn_add_number(bn, n[i] - '0')) goto error;
    }

    return 0;

    error:
    return -1;
}
