#include <stdio.h>

void printArray(float arr[], int size) {
    for (int i = 0; i < size; i++) {
        printf("%f ", arr[i]);
    }
    printf("\n");
}

int main() {
    float numbers[] = {10.1, 20.2, 30.3, 40.4, 50.5};
    int size = 5;

    printArray(numbers, size);   // passing array to function

    return 0;
}

