// test07_numbers.c : float and double arithmetic, conversions, printf formats,
// math functions, 64-bit long long and unsigned long long
#include <stdio.h>
#include <math.h>

float half(float x) { return x / 2; }
double hyp(double a, double b) { return sqrt(a * a + b * b); }

long long factorial(int n) { return n <= 1 ? 1 : n * factorial(n - 1); }

int main() {
    float f = 7.5f;
    double d = 2.0 / 3.0;
    printf("float/double: %f %.3f %.10f\n", f, half(f), d);
    printf("widths: [%8.2f] [%-8.2f] [%08.3f] [%+.1f]\n", d, d, -d, 2.25);
    printf("mixed: %.2f %.2f %d\n", f * 2 + 1, d * 3, (int) (f * 10));
    printf("compare: %d %d %d\n", f > 7.4, d < 0.5, f == 7.5);

    int i = 7;
    double avg = i / 2;                       // integer division first
    double real = i / 2.0;
    printf("division: %.1f %.1f\n", avg, real);

    printf("math: %.4f %.4f %.1f %.1f %.1f\n", sqrt(2.0), hyp(3, 4), fabs(-2.5), floor(-2.5), ceil(2.1));
    printf("pow: %.1f %.4f %.4f\n", pow(2, 10), pow(2.0, 0.5), pow(10.0, -2));
    printf("exp/log: %.5f %.5f %.5f\n", exp(1.0), log(10.0), exp(log(5.0)));
    printf("sin/cos: %.5f %.5f %.5f\n", sin(1.0), cos(0.5), sin(3.14159265358979 / 6));

    long long big = 1;
    for (i = 0; i < 40; i++) big = big * 2;
    printf("2^40 = %lld\n", big);
    printf("20! = %lld\n", factorial(20));
    long long neg = -123456789012345LL;
    printf("ll ops: %lld %lld %lld %lld\n", neg / 1000, neg % 1000, neg * 3, neg + big);
    printf("ll shifts: %lld %lld\n", big >> 35, neg >> 4);
    printf("ll compare: %d %d %d\n", neg < big, big == 1099511627776LL, -neg > big);
    unsigned long long u = 18446744073709551615ULL;
    printf("ull: %llu %llu %llu\n", u, u / 7, u % 1000);
    printf("ll hex: %llx\n", big + 255);
    double fromLL = (double) big;
    long long fromD = (long long) 12345678901.75;
    printf("ll <-> double: %.1f %lld\n", fromLL, fromD);

    int hex = 255;
    printf("ints: %5d|%-5d|%05d|%x|%X|%o|%u\n", 42, 42, 42, hex, hex, 8, -1);
    printf("chars/strings: [%c] [%5s] [%-5s] [%.2s]\n", 'z', "ab", "ab", "abcdef");
    return 0;
}
