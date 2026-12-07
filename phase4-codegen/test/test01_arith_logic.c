// test01_arith_logic.c : arithmetic, bitwise, relational and logical operators,
// compound assignment, ++ / --, ternary, comma, casts, char and unsigned arithmetic
#include <stdio.h>

int main() {
    int a = 17, b = -5, c = 3;
    printf("+ - * / %%: %d %d %d %d %d\n", a + b, a - b, a * b, a / b, a % b);
    printf("negative division: %d %d %d %d\n", -17 / 5, -17 % 5, 17 / -5, 17 % -5);
    printf("bitwise: %d %d %d %d %d %d\n", a & c, a | c, a ^ c, ~a, a << 3, b >> 1);
    printf("relational: %d %d %d %d %d %d\n", a < b, a > b, a <= 17, a >= 18, a == 17, a != 17);
    printf("logical: %d %d %d %d\n", a && b, a && 0, 0 || c, !a);

    int x = 10;
    x += 5; x -= 3; x *= 4; x /= 6; x %= 5;
    printf("compound: %d\n", x);
    x = 6; x <<= 2; x >>= 1; x &= 13; x |= 16; x ^= 5;
    printf("compound bits: %d\n", x);

    int i = 5;
    int p = i++, q = ++i, r = i--, s = --i;
    printf("inc/dec: %d %d %d %d %d\n", p, q, r, s, i);

    int big = a > c ? (b < 0 ? 100 : 200) : 300;
    int comma = (i = 2, i * 21);
    printf("ternary %d, comma %d\n", big, comma);

    // short-circuit: the right side must not run
    int calls = 0;
    if (a > 100 && ++calls) printf("never\n");
    if (a > 0 || ++calls) printf("short-circuit ok, calls = %d\n", calls);

    char ch = 'A';
    ch = ch + 2;
    int digit = '7' - '0';
    printf("char: %c %d %c\n", ch, digit, ch + 32);

    unsigned int u = 4000000000u;
    unsigned int w = u + 500000000u;          // wraps around
    printf("unsigned: %u %u %u %d\n", u, w, u / 3, u > 5);
    printf("unsigned shift: %u, signed shift: %d\n", u >> 4, (int) u >> 4);

    int m = 7;
    double avg = (double) m / 2;
    int trunc = (int) 9.99;
    int negTrunc = (int) -9.99;
    printf("casts: %.2f %d %d %d\n", avg, trunc, negTrunc, (char) 300);
    bool flag = 42;
    printf("bool: %d %d\n", flag, !flag);
    return a % c;
}
