// test03_arrays_strings.c : 1-D, 2-D and 3-D int and char arrays, initializers,
// arrays passed to functions, strings and the string library
#include <stdio.h>
#include <string.h>
#define N 6

int total(int a[], int n) {
    int s = 0, i;
    for (i = 0; i < n; i++) s += a[i];
    return s;
}

void sortArray(int a[], int n) {               // bubble sort
    int i, j, t;
    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (a[j] > a[j + 1]) { t = a[j]; a[j] = a[j + 1]; a[j + 1] = t; }
}

int trace(int m[][3], int n) {
    int i, s = 0;
    for (i = 0; i < n; i++) s += m[i][i];
    return s;
}

int main() {
    int a[N] = {42, 7, 19, 3, 25, 11};
    int i, j, k;
    sortArray(a, N);
    printf("sorted:");
    for (i = 0; i < N; i++) printf(" %d", a[i]);
    printf("  total %d\n", total(a, N));

    int m[3][3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
    int tr[3][3];
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++) tr[j][i] = m[i][j];
    printf("trace %d, tr[0][2] = %d, m[2][0] = %d\n", trace(m, 3), tr[0][2], m[2][0]);

    int cube[2][3][4];
    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
            for (k = 0; k < 4; k++) cube[i][j][k] = i * 100 + j * 10 + k;
    printf("cube: %d %d %d\n", cube[1][2][3], cube[0][1][2], cube[1][0][0]);

    int partial[5] = {1, 2};                  // the rest is 0
    printf("partial: %d %d %d\n", partial[1], partial[2], partial[4]);

    char word[20] = "compiler";
    char copy[20];
    strcpy(copy, word);
    strcat(copy, "-design");
    printf("%s has %d letters, %s has %d\n", word, (int) strlen(word), copy, (int) strlen(copy));
    printf("strcmp: %d %d %d\n", strcmp("abc", "abc") == 0, strcmp("abc", "abd") < 0, strcmp("b", "a") > 0);

    char rev[20];
    int len = strlen(word);
    for (i = 0; i < len; i++) rev[i] = word[len - 1 - i];
    rev[len] = '\0';
    printf("reversed: %s\n", rev);

    int vowels = 0;
    for (i = 0; copy[i] != '\0'; i++) {
        char c = copy[i];
        if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') vowels++;
    }
    printf("vowels: %d\n", vowels);

    char names[3][8] = {"ant", "bee", "cat"};
    names[1][0] = 'B';
    printf("names: %s %s %s %c\n", names[0], names[1], names[2], names[2][1]);

    char upper[10];
    for (i = 0; word[i]; i++) upper[i] = toupper(word[i]);
    upper[i] = 0;
    printf("upper: %s\n", upper);
    return 0;
}
