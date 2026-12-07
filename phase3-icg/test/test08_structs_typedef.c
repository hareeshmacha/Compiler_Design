// test08_structs_typedef.c : structs, nested structs, arrays of structs,
// pointers to structs (->), unions, enums, typedef, global pointers
// initialized with NULL / an address, unsigned char
enum Shape { CIRCLE, SQUARE = 4, TRIANGLE };

typedef int Length;

struct Point {
    int x;
    int y;
};

typedef struct {
    struct Point corner;              // nested struct
    Length width;
    Length height;
    enum Shape kind;
} Rect;

union Value {
    int i;
    float f;
    char c;
};

typedef struct Node {
    int data;
    struct Node *next;
} Node;

Node *freeList = NULL;
int limit = 100;
int *limitPtr = &limit;

int area(Rect *r) {
    return r->width * r->height;
}

int main() {
    Rect box;
    struct Point pts[3];
    union Value v;
    Node a, b;
    Node *walk;

    box.corner.x = 1;
    box.corner.y = 2;
    box.width = 4;
    box.height = 5;
    box.kind = SQUARE;

    pts[2].x = box.corner.x + 10;
    pts[2].y = pts[2].x * 2;

    v.f = 2.5f;
    v.i = 7;                          // all union members share offset 0

    a.data = 1;  a.next = &b;
    b.data = 2;  b.next = NULL;
    walk = &a;
    walk->next->data = 3;

    unsigned char level = 250;
    level = level + 10;               // wraps to 4
    return area(&box) + pts[2].y + v.i + *limitPtr + level + (freeList == NULL);
}
