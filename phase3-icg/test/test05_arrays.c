// test05_arrays.c : integer and char arrays, 1-D and multi-dimensional,
// initializer lists, size taken from the initializer, string initializers,
// #include / #define, adjacent strings joined, multi-character constant
#include <stdio.h>
#define SIZE 5
#define ROWS 3

int main() {
    int a[SIZE] = {1, 2, 3};          // remaining elements become 0
    int m[ROWS][4];
    int cube[2][2][2];
    char word[] = "abc";              // size 4, including '\0'
    char letters[3] = {'x', 'y', 'z'};
    char joined[] = "ab" "cd";        // one string: "abcd"
    int pair = 'ab';                  // multi-character constant (gcc warns)
    int i, j, sum = 0;

    for (i = 0; i < SIZE; i++)
        sum = sum + a[i];

    for (i = 0; i < ROWS; i++)
        for (j = 0; j < 4; j++)
            m[i][j] = i * j;

    cube[1][0][1] = m[2][3];
    letters[0] = word[2];
    sum = sum + m[i - 1][j - 1] + cube[1][0][1];
    return sum;
}
