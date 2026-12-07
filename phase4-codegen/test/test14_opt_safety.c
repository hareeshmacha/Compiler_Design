// test14_opt_safety.c : cases where a careless optimiser would be wrong.
// Each line prints what C requires; the optimised code must agree.
#include <stdio.h>

int g = 1;
int bumpGlobal() { g = g + 10; return g; }
void setTo(int *p, int v) { *p = v; }

int main() {
    int a = 5;
    int *p = &a;                    // a's address is taken: not propagated
    *p = 9;
    printf("through pointer: %d\n", a);
    setTo(&a, 12);
    printf("through call: %d\n", a);

    g = 2;
    int before = g;
    bumpGlobal();                   // globals change inside calls
    printf("global: %d %d\n", before, g);

    int i, sum = 0, k = 3;
    for (i = 0; i < 4; i++) {       // k changes in the loop: not a constant there
        sum += k;
        k = k * 2;
    }
    printf("loop: sum %d k %d\n", sum, k);

    int n = 10, m = n;              // copy, then the original changes
    n = 20;
    printf("copy: %d %d\n", n, m);

    unsigned int big = 4000000000u;
    int neg = -7;
    printf("unsigned: %u %u %d %d\n", big / 8, big % 8, neg / 4, neg % 4);   // signed: no shift
    printf("signed * 2^k: %d %d\n", neg * 8, -neg * 16);

    int arr[3] = {1, 2, 3};
    int idx = 2;
    arr[idx] = 40;                  // array element: memory, not propagated
    int *q = &arr[0];
    q[2] = q[2] + 1;
    printf("array: %d\n", arr[idx]);

    double d = 0.0;
    if (d != d) printf("nan\n"); else printf("not nan\n");   // float compare not inverted

    int flag = 0;
    int j;
    for (j = 0; j < 5; j++) if (j == 3) flag = j;
    printf("flag %d\n", flag);

    char c = 'A';
    c = c + 200;                    // wraps as a char
    printf("char wrap: %d\n", c);
    return 0;
}
