// test03_loops.c : while, do-while, for, until (custom loop),
// nested loops, break and continue
int main() {
    int i, j, sum = 0, n = 10;

    i = 0;
    while (i < n) {              // while
        sum = sum + i;
        i++;
    }

    do {                         // do-while runs at least once
        sum = sum - 1;
    } while (sum > 40);

    for (i = 0; i < n; i++) {    // for with continue and break
        if (i % 2 == 0) continue;
        if (i > 7) break;
        sum += i;
    }

    for (i = 0; i < 3; i++)      // nested loops
        for (j = 0; j < 3; j++)
            sum += i * j;

    i = 0;
    until (i >= 5) {             // until: repeats while the condition is false
        i = i + 2;
    }

    for (;;) {                   // infinite loop left with break
        if (sum > 100) break;
        sum = sum * 2;
    }
    return sum;
}
