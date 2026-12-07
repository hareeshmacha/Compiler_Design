// test04_pointers_refs.c : pointers, pointer arithmetic, multi-level pointers,
// pointers to arrays and strings, references and reference parameters
#include <stdio.h>

void swap(int *x, int *y) { int t = *x; *x = *y; *y = t; }
void swapRef(int &x, int &y) { int t = x; x = y; y = t; }
void fill(int *p, int n, int v) { int i; for (i = 0; i < n; i++) *(p + i) = v + i; }
int length(const char *s) { const char *p = s; while (*p) p++; return p - s; }
void setThroughPointer(int **pp, int v) { **pp = v; }

int main() {
    int a = 3, b = 9;
    swap(&a, &b);
    printf("swap: %d %d\n", a, b);
    swapRef(a, b);
    printf("swapRef: %d %d\n", a, b);

    int arr[5];
    fill(arr, 5, 10);
    int *p = arr;
    int *end = &arr[4];
    printf("arr: %d %d %d, elements between: %d\n", *p, *(p + 2), p[4], (int) (end - p));
    p++;
    *p += 100;
    printf("after p++: %d %d\n", arr[1], *p);

    int x = 5;
    int *px = &x;
    int **ppx = &px;
    int ***pppx = &ppx;
    ***pppx = 77;
    printf("multi-level: %d %d %d %d\n", x, *px, **ppx, ***pppx);
    setThroughPointer(&px, 88);
    printf("via int**: %d\n", x);

    int &r = x;
    r = r + 1;
    int &e = arr[2];
    e = -1;
    printf("references: %d %d\n", x, arr[2]);

    const char *msg = "pointers";
    printf("length: %d, third char: %c\n", length(msg), *(msg + 2));

    char buf[10] = "hello";
    char *q = buf;
    while (*q) { *q = *q - 32; q++; }
    printf("upper: %s\n", buf);

    int *nothing = NULL;
    if (nothing == 0 && !nothing) printf("NULL pointer\n");

    double d[3] = {1.5, 2.5, 3.5};
    double *pd = d + 1;
    printf("double pointer: %.1f %.1f\n", *pd, pd[1]);
    return 0;
}
