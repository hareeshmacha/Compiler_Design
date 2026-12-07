// test10_input.c : reading input with scanf (int, double, float, char, string,
// several values on one line), sscanf and a small menu loop.
// Input comes from test10_input.in
#include <stdio.h>

int main() {
    int n, i;
    printf("how many numbers? ");
    scanf("%d", &n);
    int values[20];
    int sum = 0, max = -1000000;
    for (i = 0; i < n; i++) {
        scanf("%d", &values[i]);
        sum += values[i];
        if (values[i] > max) max = values[i];
    }
    printf("\nsum = %d, max = %d, average = %.2f\n", sum, max, (double) sum / n);

    double price;
    float rate;
    scanf("%lf %f", &price, &rate);
    printf("price with tax: %.2f\n", price * (1 + rate / 100));

    char name[32];
    char initial;
    scanf("%s %c", name, &initial);
    printf("name = %s, initial = %c\n", name, initial);

    int day, month, year;
    scanf("%d/%d/%d", &day, &month, &year);
    printf("date: %02d-%02d-%d\n", day, month, year);

    int a, b;
    int got = sscanf("40 2", "%d %d", &a, &b);
    printf("sscanf read %d values: %d\n", got, a + b);

    int choice;
    int balance = 100;
    do {
        scanf("%d", &choice);
        switch (choice) {
            case 1: balance += 50; printf("deposit -> %d\n", balance); break;
            case 2: balance -= 30; printf("withdraw -> %d\n", balance); break;
            case 0: printf("bye\n"); break;
            default: printf("unknown choice %d\n", choice);
        }
    } while (choice != 0);
    return 0;
}
