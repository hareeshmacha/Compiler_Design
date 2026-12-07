// test09_memory_varargs_args.c : dynamic memory (malloc, calloc, realloc,
// free, sizeof), variable arguments, command-line input
int total(int count, ...) {
    va_list args;
    int i, sum = 0;
    va_start(args, count);
    for (i = 0; i < count; i++)
        sum += va_arg(args, int);
    va_end(args);
    return sum;
}

int main(int argc, char *argv[]) {
    int n = 5, i;
    int *list = (int*) malloc(n * sizeof(int));
    for (i = 0; i < n; i++)
        list[i] = i * i;

    double *vals = (double*) calloc(n, sizeof(double));
    vals[1] = 3.5;
    list = (int*) realloc(list, 2 * n * sizeof(int));

    if (argc > 1)
        printf("first argument: %s\n", argv[1]);

    printf("%d\n", total(3, list[1], list[2], list[3]));

    free(list);
    free(vals);
    return 0;
}
