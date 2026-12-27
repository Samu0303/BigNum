#include <stdio.h>
#include "bignum.h"
#include "bignum.h"
#include <stdlib.h>
#include <string.h>

int main(void) {

    const char *n = "3121233424234231212312312312323123123541092";

    printf("Testing of BigNum:\n");
    printf("n = %s\n", n);

    BIGNUM bn;
    init_bn(&bn);

    bn_from_string(&bn, n);

    char *s = bn_to_string(&bn);

    printf("s = %s\n", n);

    free(s);
}
