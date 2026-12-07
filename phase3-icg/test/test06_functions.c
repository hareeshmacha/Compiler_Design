// test06_functions.c : function definitions, prototypes, parameters,
// return values, recursion, nested calls, static locals,
// function-like macros, library functions, printf / scanf
#include <string.h>
#define MAX(a, b) ((a) > (b) ? (a) : (b))

int power(int base, int exp);         // prototype, defined later

int counter() {
    static int calls = 0;             // keeps its value between calls
    calls++;
    return calls;
}

int fib(int n) {
    if (n < 2) return n;
    return fib(n - 1) + fib(n - 2);   // recursion
}

float average(int a, int b) {
    return (a + b) / 2.0f;
}

int apply(int x, int y) {
    return power(x, y);               // a function calling a function
}

void report(int value) {
    printf("value = %d\n", value);
}

int main() {
    int n;
    scanf("%d", &n);
    int r = power(2, fib(n));         // call as an argument
    float avg = average(r, n);
    r = r + power(3, 2) + apply(2, 2);
    report(r + counter());
    char name[20] = "three";
    strcat(name, " address");         // C library functions
    r = MAX(r, (int) strlen(name)) + abs(-2);
    printf("%d %f\n", r, avg);
    return 0;
}

int power(int base, int exp) {
    int result = 1;
    while (exp > 0) {
        result = result * base;
        exp--;
    }
    return result;
}
