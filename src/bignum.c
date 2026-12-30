#include "bignum.h"
#include <math.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>

#define MAX(a,b) ((a) >= (b) ? (a) : (b))
#define MIN(a,b) ((a) < (b) ? (a) : (b))

static const size_t init_capacity = 32;

int init_bn(BIGNUM *bn) {
    
    if (!bn) goto error;
    
    bn->size = 1;
    bn->capacity = init_capacity;
    bn->num = calloc(bn->capacity,sizeof(uint8_t));
    bn->str = calloc(1,sizeof(char));

    bn->str[0] = '0';

    return 0;

    error:
    return -1;
}

void free_bn(BIGNUM *bn) {

    return;
    if (!bn) return;

    free(bn->num);
}

int resize(uint8_t **ptr, size_t size) {

    void *tmp = realloc(*ptr, size);

    if (!tmp) return -1;

    *ptr = tmp;
    return 0;
}

int resize_bn(BIGNUM *bn, size_t new_size) {

    if (!bn || !new_size) goto error;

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

static int bn_remove_zero(BIGNUM *bn) {

    if (!bn) return -1;
    
    size_t size = bn->size;

    while (size > 1 && bn->num[size-1] == 0) {
        size --;
    }

    return resize_bn(bn, size);
}

int bn_div_number(BIGNUM *bn, const uint8_t n) {

    if (!bn | !n) goto error;

    uint16_t remainder = 0;

    for (size_t i = bn->size; i > 0; i--) {

        uint16_t q = remainder * BASE  + bn->num[i-1];

        bn->num[i-1] = q / n;
        remainder = q % n;
    }

    bn_remove_zero(bn);

    return remainder;

    error:
    return -1;
}

int bn_assign(BIGNUM *bn, BIGNUM* bn2) {

    if (!bn || !bn2) goto error;

    if (resize_bn(bn,bn2->size) == -1) goto error;

    memcpy(bn->num, bn2->num, bn->size);

    // string representation
    size_t len = strlen(bn2->str);

    char *tmp = realloc(bn->str, len+1);
    if (!tmp) goto error;
    bn->str = tmp;
    strcpy(bn->str, bn2->str);

    return 0;

    error:
    return -1;
}

bool bn_is_zero(BIGNUM *bn) {

    if (!bn) return false;

    return (bn->size == 1 && !bn->num[0]);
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

    char *tmp = realloc(bn->str, n_len);
    if (!tmp) goto error;
    bn->str = tmp;
    strcpy(bn->str, n);

    return 0;

    error:
    return -1;
}

char *bn_to_string(BIGNUM *bn) {

    if (!bn) goto error;

    size_t digits = (size_t)(ceil(bn->size * (log_10(BASE))));

    char *s = calloc(digits + 1, sizeof(char));
    size_t s_index = digits;

    BIGNUM bn2;
    init_bn(&bn2);
    bn_assign(&bn2, bn);

    int remainder = 0;

    do {
        
        remainder = bn_div_number(&bn2, 10);
        if (remainder == -1) goto error;

        s[--s_index] = remainder + '0';
    } while (!bn_is_zero(&bn2));

    memmove(s, s + s_index, digits - s_index + 1);

    free_bn(&bn2);

    return s;

    error:
    return NULL;
}

int bn_cmp(BIGNUM *bn1, BIGNUM *bn2) {

    if (bn1->size < bn2->size) return -1;
    if (bn1->size > bn2->size) return 1;

    for (size_t i = bn1->size; i > 0; i--) {

        if (bn1->num[i-1] < bn2->num[i-1]) return -1;
        if (bn1->num[i-1] > bn2->num[i-1]) return 1;
    }

    return 0;
}

bool bn_equal(BIGNUM *bn1, BIGNUM *bn2) {
    
    return bn_cmp(bn1, bn2) == 0;
}

bool bn_g(BIGNUM *bn1, BIGNUM *bn2) {

    return bn_cmp(bn1, bn2) > 0;
}

bool bn_ge(BIGNUM *bn1, BIGNUM *bn2) {

    return bn_cmp(bn1, bn2) >= 0;
}

bool bn_l(BIGNUM *bn1, BIGNUM *bn2) {

    return bn_cmp(bn1, bn2) < 0;
}

bool bn_le(BIGNUM *bn1, BIGNUM *bn2) {

    return bn_cmp(bn1, bn2) <= 0;
}

static int bn_add_abs(BIGNUM *res, BIGNUM *bn1, BIGNUM *bn2) {

    if (!res || !bn1 || !bn2) goto error;

    size_t size = bn1->size > bn2->size
                ? bn1->size : bn2->size;

    if (resize_bn(res, size)) goto error;

    uint8_t carry = 0;

    for (size_t i = 0; i < size; i++) {

        uint8_t a = i < bn1->size ? bn1->num[i] : 0;
        uint8_t b = i < bn2->size ? bn2->num[i] : 0;

        uint16_t sum = a + b + carry;

        res->num[i] = sum % BASE;
        carry = sum / BASE;
    }

    if (carry) {
        if (resize_bn(res, size + 1)) goto error;
        res->num[size] = carry;
    }

    free(res->str);
    res->str = bn_to_string(res);

    return 0;

    error:
    return -1;
}

static int bn_mul_abs(BIGNUM *res, BIGNUM *bn1, BIGNUM *bn2) {

    if (!res || !bn1 || !bn2) goto error;

    size_t size = bn1->size + bn2->size;

    if (resize_bn(res, size)) goto error;

    memset(res->num,0,res->size);

    // small factor and big factor
    BIGNUM *sf = (bn1->size < bn2->size) ?  bn1 : bn2;
    BIGNUM *bf = (sf == bn1) ? bn2 : bn1;

    for (size_t i = 0; i < sf->size; i++) {

        uint8_t carry = 0;

        for (size_t j = 0; j < bf->size; j++) {
            
            uint16_t prod = res->num[i+j] + sf->num[i] * bf->num[j] + carry;

            res->num[i+j] = prod % BASE;
            carry = prod / BASE;
        }
        res->num[i+bf->size] = carry;
    }

    if(bn_remove_zero(res)) goto error;

    free(res->str);
    res->str = bn_to_string(res);

    if(!res->str) goto error;

    return 0;

    error:
    return -1;
}

static int bn_sub_abs(BIGNUM *res, BIGNUM *bn1, BIGNUM *bn2) {

    if (!bn1 || !bn2) goto error;

    assert(bn_ge(bn1,bn2));

    size_t size = bn1->size;

    if(resize_bn(res, size)) goto error;

    uint8_t borrow = 0;

    for (size_t i = 0; i < bn1->size; i++) {

        int16_t bi = i < bn2->size ? bn2->num[i] : 0;

        int16_t sub = bn1->num[i] - bi - borrow;

        res->num[i] = sub;
        borrow = sub < 0;
    }

    if (bn_remove_zero(res)) goto error;

    free(res->str);
    res->str = bn_to_string(res);

    if(!res->str) goto error;

    return 0;

    error:
    return -1;
}