// test14_c_features.c : 64-bit long long, unsigned arithmetic and
// comparisons, literal suffixes, designated initializers, brace elision,
// anonymous struct members, = {}, i[a], function overloading and functions
// returning references
#include <stdio.h>

struct Point { int x, y; };
struct Packet {
    int kind;
    struct { int word; char bytes[4]; };      // anonymous member
    short tail;
};
struct Line { struct Point a, b; char tag[4]; };

int pick(int v) { return 1; }                // overloaded functions
int pick(double v) { return 2; }
int pick(char *s) { return 3; }
int pick(int a, int b) { return 4; }

int &element(int a[], int i) { return a[i]; }            // returns a reference
int &larger(int &a, int &b) { return a > b ? a : b; }
double half(const double &v) { return v / 2; }           // const reference to a value

int table[6] = {[4] = 9, [1] = 7};           // designated, the rest is 0

int main() {
    long long big = 100000;
    big = big * big + 7;                     // needs 64 bits
    unsigned long long huge = 18000000000000000000ULL;
    unsigned short us = 65535;
    us++;                                    // wraps to 0
    unsigned int u = 4294967295u;
    printf("%lld %llu %d %u\n", big, huge / 10, us, u + 2);
    printf("%d %d %d\n", -1 < 1u, (char) 321, (unsigned int) -1 > 100u);

    struct Point p = {.y = 2, .x = 1};
    struct Line ln = {1, 2, 3, 4, "ab"};     // brace elision: a = {1, 2}, b = {3, 4}
    struct Packet k = {1, {0x01020304}, 9};
    struct Point zero = {};
    k.bytes[1] = 'x';
    printf("%d %d | %d %d %s | %d %d %c %d | %d\n", p.x, p.y, ln.a.y, ln.b.x, ln.tag,
           k.kind, k.word, k.bytes[1], k.tail, zero.x + zero.y);
    printf("%d %d %d %d\n", table[0], table[1], table[4], 2[table]);

    char text[4] = "abc";
    printf("%d %d %d %d %d\n", pick(1), pick(2.5), pick(text), pick(1, 2), pick('c'));

    int data[3] = {5, 6, 7}, x = 3, y = 8;
    element(data, 1) = 60;
    element(data, 2)++;
    larger(x, y) = 0;
    printf("%d %d %d %d %.2f\n", data[1], data[2], x, y, half(5));
    return 0;
}
