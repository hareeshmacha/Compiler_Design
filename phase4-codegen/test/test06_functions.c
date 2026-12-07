// test06_functions.c : recursion, functions as arguments of functions,
// variable arguments, function overloading, static local variables,
// global variables, prototypes
#include <stdio.h>
#include <stdarg.h>

int fib(int n);                                   // prototype, defined below
int hanoiMoves = 0;

void hanoi(int n, char from, char to, char via) {
    if (n == 0) return;
    hanoi(n - 1, from, via, to);
    hanoiMoves++;
    hanoi(n - 1, via, to, from);
}

int gcd(int a, int b) { return b == 0 ? a : gcd(b, a % b); }
int power(int base, int e) { return e == 0 ? 1 : base * power(base, e - 1); }

int add(int a, int b) { return a + b; }
int sub(int a, int b) { return a - b; }
int mul(int a, int b) { return a * b; }
int apply(int which, int x, int y) {               // chooses a function by number
    switch (which) {
        case 0: return add(x, y);
        case 1: return sub(x, y);
        default: return mul(x, y);
    }
}

int sum(int count, ...) {                         // variable arguments
    va_list ap;
    int i, s = 0;
    va_start(ap, count);
    for (i = 0; i < count; i++) s += va_arg(ap, int);
    va_end(ap);
    return s;
}

double mean(int count, ...) {
    va_list ap;
    double s = 0;
    int i;
    va_start(ap, count);
    for (i = 0; i < count; i++) s += va_arg(ap, double);
    va_end(ap);
    return s / count;
}

int area(int side) { return side * side; }                  // overloaded
int area(int w, int h) { return w * h; }
double area(double r) { return 3.14159 * r * r; }

int counter() {
    static int calls = 0;                       // keeps its value between calls
    calls++;
    return calls;
}

int main() {
    printf("fib: %d %d %d\n", fib(1), fib(10), fib(20));
    hanoi(5, 'A', 'C', 'B');
    printf("hanoi(5): %d moves\n", hanoiMoves);
    printf("gcd %d, power %d\n", gcd(84, 36), power(3, 5));

    int i;
    for (i = 0; i < 3; i++) printf("op%d: %d  ", i, apply(i, 12, 4));
    printf("\n");
    printf("nested calls: %d %d\n", mul(add(1, 2), sub(9, 2)), add(mul(2, 3), apply(2, 2, 3)));

    printf("varargs: %d %d %.2f\n", sum(3, 1, 2, 3), sum(5, 10, 20, 30, 40, 50), mean(4, 1.0, 2.5, 3.5, 5.0));
    printf("overloading: %d %d %.2f\n", area(4), area(3, 5), area(1.0));
    counter(); counter();
    printf("static: %d\n", counter());
    return 0;
}

int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
