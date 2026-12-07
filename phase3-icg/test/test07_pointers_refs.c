// test07_pointers_refs.c : address-of, dereference, multi-level pointers,
// pointer arithmetic, pointers into arrays, references
void swap(int &a, int &b) {           // reference parameters
    int t = a;
    a = b;
    b = t;
}

void setThroughPointer(int *p, int v) {
    *p = v;
}

int main() {
    int x = 5, y = 9;
    int *p = &x;
    int **pp = &p;                    // pointer to pointer
    int ***ppp = &pp;                 // three levels
    int arr[4] = {10, 20, 30, 40};
    int *q = arr;                     // array decays to pointer

    *p = 6;
    **pp = 7;
    ***ppp = 8;

    q = q + 2;                        // moves 2 * 4 bytes
    *q = 35;
    q++;
    y = *q + *(arr + 1);
    int gap = q - arr;                // pointer difference in elements

    int &r = x;                       // reference
    r = 100;
    swap(x, y);
    setThroughPointer(&arr[0], gap);
    return x + y;
}
