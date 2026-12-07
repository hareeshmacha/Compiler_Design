// test13_optimizations.c : code that the optimiser improves (compare
// test/output/test13_optimizations.ir with .opt.ir, or build with -O0):
// constant folding and propagation, algebraic simplification, strength
// reduction, copy propagation, dead and unreachable code, jump optimisation
#include <stdio.h>
#define SIZE 64

int sieve(int limit) {                       // primes below limit
    char composite[200];
    int i, j, count = 0;
    for (i = 0; i < limit; i++) composite[i] = 0;
    for (i = 2; i < limit; i++) {
        if (composite[i]) continue;
        count++;
        for (j = i * i; j < limit; j += i) composite[j] = 1;
    }
    return count;
}

int matrix() {                               // 8 x 8 matrix product, trace
    int a[8][8], b[8][8], c[8][8];
    int i, j, k, trace = 0;
    for (i = 0; i < 8; i++)
        for (j = 0; j < 8; j++) { a[i][j] = i + j; b[i][j] = i - j; }
    for (i = 0; i < 8; i++)
        for (j = 0; j < 8; j++) {
            int s = 0;
            for (k = 0; k < 8; k++) s += a[i][k] * b[k][j];
            c[i][j] = s;
        }
    for (i = 0; i < 8; i++) trace += c[i][i];
    return trace;
}

int main() {
    int width = 4, height = 8;               // constant propagation + folding
    int area = width * height;               //   -> area = 32
    int perimeter = 2 * (width + height);    //   -> perimeter = 24
    int unused = area * 1000;                // dead: never used
    int x = area + 0;                        // algebraic: x = area
    int y = x * 1;                           //   y = x
    int z = y * 0;                           //   z = 0
    int copy = x;                            // copy propagation
    int doubled = copy * 8;                  // strength reduction: << 3
    unsigned int u = 1000;
    unsigned int q = u / 16, r = u % 16;     // >> 4 and & 15
    printf("area %d perimeter %d x %d y %d z %d doubled %d q %u r %u\n",
           area, perimeter, x, y, z, doubled, q, r);

    if (SIZE > 100) printf("never printed\n");   // condition known: removed
    while (0) printf("never\n");                 // unreachable loop: removed

    int total = 0, i;
    for (i = 0; i < SIZE; i++) total += i * 4;   // i * 4 -> i << 2
    printf("total %d\n", total);
    printf("primes below 200: %d\n", sieve(200));
    printf("matrix trace: %d\n", matrix());
    return 0;
}
