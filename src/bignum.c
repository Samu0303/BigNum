#include "bignum.h"
#include <ctype.h>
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
    bn->positive = true;

    return 0;

    error:
    return -1;
}

BIGNUM *init_bn_from_string(char *n, size_t base) {

    BIGNUM *bn = malloc(sizeof(BIGNUM));

    if (!bn || init_bn(bn)) goto error;

    char *s = n ? n : "0";

    if (bn_from_string(bn, s, base)) {
        free_bn(bn);
        goto error;
    }

    return bn;

    error:
    free(bn);
    return NULL;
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

    bn->positive = bn2->positive;

    return 0;

    error:
    return -1;
}

bool bn_is_zero(BIGNUM *bn) {

    if (!bn) return false;

    return (bn->size == 1 && !bn->num[0] && bn->positive);
}

static int char_to_digit(char c) {

    c = toupper(c);

    if ('0' <= c && c <= '9') {
        return c - '0';
    }
    else if ('A' <= c && c <= 'F') {
        return c - 'A' + 10;
    }
    
    return -1;
}

int bn_from_string(BIGNUM *bn, const char *n, size_t base) {

    if (!bn || !n) goto error;
    if (base < 2 || base > 16) goto error;

    if (resize_bn(bn, 1)) goto error;
    memset(bn->num, 0, bn->size);

    // sign
    bool positive = *n != '-';
    if (!positive) n++;

    // prefix
    if (n[0] == '0' && n[1]) {

        int prefix = tolower((unsigned char)n[1]);

        switch (base) {
        case 2:
            if (prefix == 'b') n += 2;
            break;
        case 8:
            if (prefix == 'o') n += 2;
            break;
        case 16:
            if (prefix == 'x') n += 2;
            break;
        }
    }

    for (size_t i = 0; n[i]; i++) {

        int digit = char_to_digit(n[i]);

        if (digit < 0 || digit >= base) goto error;

        if (bn_mul_number(bn, base)) goto error;
        if (bn_add_number(bn, digit)) goto error;
    }

    bn->positive = bn_is_zero(bn) || positive;

    return 0;

    error:
    return -1;
}

char *bn_to_string(BIGNUM *bn) {

    if (!bn) goto error;

    size_t digits = (size_t)(ceil(bn->size * (log_10(BASE))));

    char *s = calloc(digits + 1 + !bn->positive, sizeof(char));
    size_t s_index = digits;

    BIGNUM bn2;
    init_bn(&bn2);
    bn_assign(&bn2, bn);

    bn2.positive = true;

    char *tmp = s;
    if (!bn->positive) {
        tmp[0] = '-';
        tmp++;
    }

    int remainder = 0;

    do {
        
        remainder = bn_div_number(&bn2, 10);
        if (remainder == -1) goto error;

        tmp[--s_index] = remainder + '0';
    } while (!bn_is_zero(&bn2));

    memmove(tmp, tmp + s_index, digits - s_index + 1);

    free_bn(&bn2);

    return s;

    error:
    return NULL;
}

int bn_cmp_abs(BIGNUM *bn1, BIGNUM *bn2) {

    if (!bn1 || !bn2) return -1;

    if (bn1->size < bn2->size) return -1;
    if (bn1->size > bn2->size) return 1;

    for (size_t i = bn1->size; i > 0; i--) {

        if (bn1->num[i-1] < bn2->num[i-1]) return -1;
        if (bn1->num[i-1] > bn2->num[i-1]) return 1;
    }

    return 0;
}

int bn_cmp(BIGNUM *bn1, BIGNUM *bn2) {

    if (!bn1 || !bn2) return -1;

    if (bn1->positive && !bn2->positive) {
        return 1;
    }
    else if (!bn1->positive && bn2->positive) {
        return -1;
    }

    if (!bn1->positive &&  !bn2->positive) {
        BIGNUM *tmp = bn2;
        bn2 = bn1;
        bn1 = tmp;
    }

    return bn_cmp_abs(bn1,bn2);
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

    return 0;

    error:
    return -1;
}

static int bn_sub_abs(BIGNUM *res, BIGNUM *bn1, BIGNUM *bn2) {

    if (!bn1 || !bn2) goto error;

    assert(bn_cmp_abs(bn1,bn2) >= 0);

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

    return 0;

    error:
    return -1;
}

int bn_negate(BIGNUM *bn) {
    
    if (!bn || bn_is_zero(bn)) return -1;

    bn->positive = !bn->positive;

    return 0;
}

int bn_add(BIGNUM *res, BIGNUM *bn1, BIGNUM *bn2) {

    if (!res || !bn1 || !bn2) goto error;

    bool positive;

    if (bn1->positive == bn2->positive) {

        positive = bn1->positive;

        if (bn_add_abs(res, bn1, bn2)) goto error;
    }
    else {

        if (bn_cmp_abs(bn1,bn2) >= 0) {

            positive = bn1->positive;
            if (bn_sub_abs(res, bn1, bn2)) goto error;
        }
        else {

            positive = bn2->positive;
            if (bn_sub_abs(res, bn2, bn1)) goto error;
        }
    }

    res->positive = bn_is_zero(res) || positive;

    return 0;

    error:
    return -1;
}

int bn_sub(BIGNUM *res, BIGNUM *bn1, BIGNUM *bn2) {

    if (!res || !bn1 || !bn2) goto error;

    bool positive;

    if (bn1->positive != bn2->positive) {

        positive = bn1->positive;

        if(bn_add_abs(res, bn1, bn2)) goto error;
    }
    else {

        if (bn_cmp_abs(bn1, bn2) >= 0) {
            
            positive = bn1->positive;

            if (bn_sub_abs(res, bn1, bn2)) goto error;
        }
        else {

            positive = !bn1->positive;

            if (bn_sub_abs(res, bn2, bn1)) goto error;
        }
    }

    res->positive = bn_is_zero(res) || positive;

    return 0;

    error:
    return -1;
}

int bn_mul(BIGNUM *res, BIGNUM *bn1, BIGNUM *bn2) {

    if (!res || !bn1 || !bn2) goto error;

    bool positive = !(bn1->positive ^ bn2->positive);

    if (bn_mul_abs(res, bn1, bn2)) goto error;

    res->positive = bn_is_zero(res) || positive;

    return 0;

    error:
    return -1;
}
