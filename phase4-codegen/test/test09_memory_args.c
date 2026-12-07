// test09_memory_args.c : dynamic memory (malloc, calloc, realloc, free),
// a linked list, command-line arguments (argc / argv), sprintf and sscanf
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Node { int value; struct Node *next; };

struct Node *push(struct Node *head, int v) {
    struct Node *n = (struct Node *) malloc(sizeof(struct Node));
    n->value = v;
    n->next = head;
    return n;
}

int main(int argc, char *argv[]) {
    int i;
    printf("argc = %d\n", argc);
    for (i = 1; i < argc; i++) printf("argv[%d] = %s\n", i, argv[i]);
    int total = 0;
    for (i = 1; i < argc; i++) total += atoi(argv[i]);
    printf("sum of arguments = %d\n", total);

    int n = 5;
    int *squares = (int *) malloc(n * sizeof(int));
    for (i = 0; i < n; i++) squares[i] = i * i;
    squares = (int *) realloc(squares, 2 * n * sizeof(int));     // old values kept
    for (i = n; i < 2 * n; i++) squares[i] = i * i;
    printf("squares: %d %d %d\n", squares[2], squares[4], squares[9]);
    free(squares);

    double *zeros = (double *) calloc(4, sizeof(double));
    printf("calloc: %.1f %.1f\n", zeros[0], zeros[3]);
    free(zeros);

    struct Node *list = NULL;
    for (i = 1; i <= 4; i++) list = push(list, i * 10);
    printf("list:");
    struct Node *p;
    for (p = list; p != NULL; p = p->next) printf(" %d", p->value);
    printf("\n");
    while (list) { struct Node *next = list->next; free(list); list = next; }

    int *one = (int *) malloc(sizeof(int));
    *one = 41;
    (*one)++;
    printf("malloc int: %d\n", *one);
    free(one);

    char line[64];
    sprintf(line, "%s-%d-%.2f", "report", 7, 3.14159);
    printf("sprintf: %s (%d chars)\n", line, (int) strlen(line));

    int x, y;
    int got = sscanf(line, "report-%d-%d", &x, &y);
    printf("sscanf read %d values: %d %d\n", got, x, y);
    return 0;
}
