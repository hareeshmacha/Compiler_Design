// test13_tricky_cases.c : constructs that compilers often get wrong --
// value of x++, ++ on array elements / fields / *p, sizeof(type), pointer
// arithmetic, scopes of for-loop variables and blocks, &a[i], case with
// char and constant expressions, the comma operator, escapes in strings,
// global strings and float arithmetic
struct S { int a; char b; double c; };
char greeting[] = "hey";
char *motto = "yo";

int main() {
    int i = 5;
    int k = i++;                      // k = 5, i = 6
    int a[4] = {1, 2, 3, 4};
    int j = 1;
    a[j++] = 9;                       // a[1] = 9, j = 2
    a[2]++;  --a[0];
    struct S s;
    s.a = 1;  s.a++;
    int *p = &a[3];
    (*p)++;  ++*p;                    // a[3] = 6
    printf("%d %d %d %d %d %d %d %d\n", k, i, j, a[0], a[1], a[2], a[3], s.a);

    printf("%d %d %d\n", (int) sizeof(int), (int) sizeof(char), (int) sizeof(struct S));
    int n3 = 3;
    printf("%d %d %d\n", (int) (sizeof(int) + 1), (int) (sizeof(int) * n3), (int) (sizeof(char) - 1));   // not casts of +1, *n3, -1
    int *q = a;
    printf("%d %d %d\n", *(q + 2), (int) (&a[3] - a), *(a + 1));

    int total = 0;
    for (int n = 0; n < 3; n++) total += n;      // n reused in two loops
    for (int n = 0; n < 2; n++) total += 10;
    int x = 2;
    { int x = 3; x = x + 1; total += x; }        // inner x shadows outer x
    printf("%d %d\n", total, x);

    char c = 'b';
    int r = 0;
    switch (c) { case 'a': r = 1; break; case 'b': r = 2; break; }
    switch (7) { case 3 + 4: r += 100; break; case -1: r = 0; }
    int m, n;
    for (m = 0, n = 10; m < n; m++, n--);        // comma operator
    printf("%d %d %d\n", r, m, n);

    printf("tab:\t| backslash:\\ | quote:\" |\n");
    printf("%s %s %c\n", greeting, motto, greeting[1]);
    float f = 3.5;
    double third = 1.0 / 3;
    printf("%.2f %.4f %d\n", f / 2, third, (int) (f * 3));
    return 0;
}
