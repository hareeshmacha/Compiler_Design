// test02_if_else.c : if, if-else, else-if chains, nesting and
// short-circuit conditions (&&, ||, !)
int classify(int n) {
    int kind;
    if (n < 0)
        kind = -1;
    else if (n == 0)
        kind = 0;
    else if (n > 0 && n < 10)
        kind = 1;
    else
        kind = 2;
    return kind;
}

int main() {
    int x = 7, y = 0, z = 3;
    if (x > 5) y = 1;
    if (x > 5 && z < 2 || !y) {
        y = 2;
    } else {
        if (z) y = 3;
        else y = 4;
    }
    if (!(x == 7)) y = 5;
    return classify(x) + y;
}
