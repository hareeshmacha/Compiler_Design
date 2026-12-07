// test15_globals_members.c : global pointers that start at an array element
// or a field, objects inside objects (their constructors run first), global
// objects (constructed before main), and unions without a name
#include <stdio.h>

int grid[3][4] = {{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}};
struct Rec { int a; int b[3]; } rec = {1, {20, 30, 40}};
int *row1 = grid[1];                  // address of a row
int *cell = &grid[2][3];              // address of an element
int *field = &rec.b[1];               // address inside a struct
int *fifth = &grid[0][0] + 5;         // address plus an offset

class Point {
public:
    int x, y;
    Point() { x = 7; y = 8; }
};

class Segment {                       // objects inside an object
public:
    Point from, to;
    int length;
    Segment() { length = from.x + to.y; }
};

class Board {                         // an array of objects inside an object
    Point marks[4];
    int used;
public:
    Board() { used = 0; }
    void put(int i, int v) { marks[i].x = v; used++; }
    int sum() { int i, s = 0; for (i = 0; i < 4; i++) s += marks[i].x; return s; }
    int count() { return used; }
};

Point origin;                         // global objects
Segment segments[2];

typedef union { int whole; unsigned char bytes[4]; } Word;          // union without a name
struct Value { int kind; union { int i; float f; } as; };            // unnamed union member type

int main() {
    printf("%d %d %d %d %d\n", row1[0], *cell, *field, *fifth, rec.a);
    *cell = 99;
    printf("grid[2][3] = %d\n", grid[2][3]);

    Segment s;
    printf("segment %d %d %d\n", s.from.x, s.to.y, s.length);
    Board b;
    b.put(1, 100);
    printf("board sum %d, %d move(s)\n", b.sum(), b.count());

    printf("globals %d %d %d\n", origin.x, segments[1].length, segments[0].to.x);

    Word w;
    w.whole = 258;
    printf("bytes %d %d\n", w.bytes[0], w.bytes[1]);
    struct Value v;
    v.kind = 1;
    v.as.f = 2.5f;
    printf("value %.1f, size %d\n", v.as.f, (int)sizeof(v));
    return 0;
}
