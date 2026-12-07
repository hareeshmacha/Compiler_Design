// test05_structs_unions.c : structures, nested structures, arrays of structures,
// pointers to structures (->), structs passed and returned by value, struct copy,
// unions, enums and typedef
#include <stdio.h>

struct Point { int x, y; };
struct Rect { struct Point topLeft, bottomRight; char name[8]; };
typedef struct { char name[12]; int marks[3]; double avg; } Student;
union Value { int i; float f; char bytes[4]; };
enum Color { RED, GREEN = 5, BLUE };
typedef enum Color Color;
typedef int Number;

struct Point makePoint(int x, int y) { struct Point p; p.x = x; p.y = y; return p; }
struct Point add(struct Point a, struct Point b) { return makePoint(a.x + b.x, a.y + b.y); }
int area(struct Rect *r) {
    return (r->bottomRight.x - r->topLeft.x) * (r->bottomRight.y - r->topLeft.y);
}
void average(Student *s) {
    s->avg = (s->marks[0] + s->marks[1] + s->marks[2]) / 3.0;
}

struct Point origin = {0, 0};
Student best = {"Ravi", {90, 80, 70}, 0.0};

int main() {
    struct Point p = makePoint(3, 4);
    struct Point q = add(p, makePoint(10, 20));
    printf("points: (%d,%d) (%d,%d) origin (%d,%d)\n", p.x, p.y, q.x, q.y, origin.x, origin.y);

    struct Rect r = {{1, 2}, {6, 10}, "box"};
    printf("rect %s area %d\n", r.name, area(&r));

    struct Rect copy = r;                     // whole struct copied
    copy.topLeft.x = 5;
    printf("copy: %d, original: %d\n", copy.topLeft.x, r.topLeft.x);

    Student cls[3] = {{"Asha", {50, 60, 70}, 0}, {"Bala", {88, 92, 95}, 0}, {"Chitra", {40, 45, 60}, 0}};
    int i, top = 0;
    for (i = 0; i < 3; i++) {
        average(&cls[i]);
        if (cls[i].avg > cls[top].avg) top = i;
    }
    printf("topper %s %.2f\n", cls[top].name, cls[top].avg);
    average(&best);
    printf("global %s %.1f\n", best.name, best.avg);

    Student *sp = &cls[2];
    sp->marks[0] = 100;
    printf("via pointer: %s %d\n", sp->name, cls[2].marks[0]);

    union Value v;
    v.i = 0x41424344;
    printf("union: %c%c%c%c size %d\n", v.bytes[0], v.bytes[1], v.bytes[2], v.bytes[3], (int) sizeof(union Value));
    v.f = 1.5f;
    printf("union float: %.2f\n", v.f);

    Color c = BLUE;
    Number n = c + GREEN;
    printf("enum: %d %d %d, typedef: %d\n", RED, GREEN, c, n);
    printf("sizes: %d %d %d\n", (int) sizeof(struct Point), (int) sizeof(struct Rect), (int) sizeof(Student));
    return 0;
}
