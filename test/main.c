#include <stdio.h>
#include "bignum.h"
#include "bignum.h"
#include <stdlib.h>
#include <string.h>

int main(void) {

    const char *n = "3121233424234231212312312312323123123541092";
    const char *n2 = "31212334242382347489237489234982342344231212312312312323123123541092";

    printf("Testing of BigNum:\n");

    BIGNUM bn1;
    init_bn(&bn1);
    bn_from_string(&bn1, n);
    BIGNUM bn2;
    init_bn(&bn2);
    bn_from_string(&bn2, n2);
    BIGNUM bn3;
    init_bn(&bn3);
    bn_add(&bn3, &bn1, &bn2);

    char *s1 = bn_to_string(&bn1);
    char *s2 = bn_to_string(&bn2);
    char *s3 = bn_to_string(&bn3);

    printf("s = %s\n", s1);
    printf("s = %s\n", s2);
    printf("s = %s\n", s3);
}
