// test01_expressions.c : arithmetic, relational, logical, bitwise and unary
// operators, compound assignment, ++ / --, casts and the ?: operator
int main() {
    int a = 10, b = 3, c;
    float f;
    double d;

    c = a + b * 2 - (a - b) / 2 % 3;     // precedence and parentheses
    c = -a + ~b;                          // unary minus, bitwise not
    c = (a & b) | (a ^ b);                // bitwise and / or / xor
    c = a << 2 >> 1;                      // shifts

    c += 5;  c -= 1;  c *= 2;  c /= 3;  c %= 4;
    c <<= 1; c >>= 1; c &= 7;  c |= 8;  c ^= 1;

    a++;  ++a;  b--;  --b;
    c = a++ + --b;

    c = a < b;                            // relational value: 0 or 1
    c = (a == b) || (a != 0 && !(b >= 5));

    f = a / 2.0f;                         // int -> float conversion
    d = f * 1.5;                          // float -> double conversion
    c = (int) d + (int) f;                // explicit casts

    c = a > b ? a : b;                    // conditional operator
    return c;
}
