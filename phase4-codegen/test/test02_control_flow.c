// test02_control_flow.c : if-else chains, while, do-while, for, until,
// nested loops, switch with fall-through, break, continue and goto
#include <stdio.h>

const char* grade(int marks) {
    if (marks >= 90) return "A";
    else if (marks >= 75) return "B";
    else if (marks >= 50) return "C";
    else return "F";
}

int main() {
    int i, j;
    printf("grades: %s %s %s %s\n", grade(95), grade(80), grade(60), grade(10));

    int n = 0, sum = 0;
    while (n < 10) { n++; if (n % 2 == 0) continue; sum += n; }
    printf("while: sum of odd = %d\n", sum);

    int k = 100, steps = 0;
    do { k /= 3; steps++; } while (k > 0);
    printf("do-while: %d steps\n", steps);

    int t = 1;
    until (t > 1000) t *= 3;
    printf("until: %d\n", t);

    printf("triangle:\n");
    for (i = 1; i <= 4; i++) {
        for (j = 1; j <= i; j++) printf("%d ", j);
        printf("\n");
    }

    int found = -1;
    for (i = 2; i < 50; i++) {
        if (i * i > 300) { found = i; break; }
    }
    printf("break at %d\n", found);

    for (i = 0; i < 7; i++) {
        switch (i) {
            case 0: printf("zero "); break;
            case 1:
            case 2: printf("small "); break;
            case 3: printf("three ");        // falls through
            case 4: printf("four "); break;
            default: printf("big ");
        }
    }
    printf("\n");

    char op = '*';
    switch (op) {
        case '+': printf("plus\n"); break;
        case '*': printf("times\n"); break;
    }

    // goto: leave two loops at once
    for (i = 0; i < 5; i++)
        for (j = 0; j < 5; j++)
            if (i * j == 6) goto done;
done:
    printf("goto: i = %d, j = %d\n", i, j);

    int countdown = 3;
again:
    printf("%d ", countdown);
    countdown--;
    if (countdown > 0) goto again;
    printf("liftoff\n");
    return 0;
}
