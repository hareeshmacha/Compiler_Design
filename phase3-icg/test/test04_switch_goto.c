// test04_switch_goto.c : switch with case fall-through and default,
// break inside switch and loop, goto with labels
int grade(int marks) {
    int g;
    switch (marks / 10) {
        case 10:
        case 9:  g = 1; break;      // two labels share one body
        case 8:  g = 2; break;
        case 7:  g = 3;             // falls through into case 6
        case 6:  g = g + 1; break;
        default: g = 5;
    }
    return g;
}

int main() {
    int i = 0, total = 0;
    while (1) {
        switch (i) {
            case 0: total += 1; break;   // leaves the switch, not the loop
            case 1: total += 2; break;
            default: break;
        }
        i++;
        if (i == 3) goto finish;         // jump out of the loop
    }
finish:
    total = total + grade(85);
    if (total < 0) goto finish;
    return total;
}
