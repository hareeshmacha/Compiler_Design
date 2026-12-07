// test11_syntax_error.c : a program with syntax errors;
// every error is reported and no intermediate code is generated
int main() {
    int a = 5
    int b = a * ;
    if (a > b {
        a = 1;
    }
    return a;
}
