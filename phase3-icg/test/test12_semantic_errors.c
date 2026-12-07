// test12_semantic_errors.c : errors found while generating code;
// all are reported and no intermediate code is generated
class Base {
public:
    int id;
};

class Derived : public Base {         // inheritance is not supported
public:
    int extra;
};

struct Pair { int first; int second; };

class Secret {
    int code;                         // private by default
public:
    Secret() { code = 7; }
};

class Old {
    int v;
    static int shared;                // static class member: not supported
public:
    Old(int a) { v = a; }             // constructor with arguments: not supported
    Old() : v(0) { }                  // initializer list: not supported
    ~Old() { }                        // destructor: not supported
    friend int peek(Old o);           // friend: not supported
};

int square(int x) { return x * x; }

int noValue() {
    return;                           // 'return' with no value in an int function
}

int main() {
    struct Pair p;
    Secret s1;
    Secret s2(42);                    // no constructor takes 1 argument
    int leak = s2.code;               // private member
    int y = undefinedVar + 1;         // undeclared variable
    p.third = 2;                      // no such member
    y = square(1, 2);                 // wrong number of arguments
    int *heap = new int;              // new is not supported (use malloc)
    delete heap;                      // delete is not supported (use free)
    FILE *fp = fopen("out.txt", "w"); // file manipulation is not supported
    int (*op)(int) = square;          // function pointers are not supported
    break;                            // break outside a loop
    goto nowhere;                     // undefined label
    char *text = 5;                   // int stored in a pointer
    int count = &y;                   // pointer stored in an int
    int y = 3;                        // y declared twice in the same scope
    y();                              // y is not a function
    const int LIMIT = 10;
    LIMIT = 20;                       // assignment to a const variable
    return y;
}
