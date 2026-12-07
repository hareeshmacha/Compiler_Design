// test08_classes.c : classes and objects - private / public members, methods,
// this, default constructors, methods defined outside the class, objects
// passed to functions, pointers to objects, arrays of objects
#include <stdio.h>

class Account {
private:
    int balance;
    int transactions;
public:
    Account() { balance = 0; transactions = 0; }
    void deposit(int amount) {
        if (amount > 0) { balance += amount; transactions++; }
    }
    bool withdraw(int amount) {
        if (amount > balance) return false;
        balance -= amount;
        transactions++;
        return true;
    }
    int getBalance() const { return this->balance; }
    int getTransactions() const { return transactions; }
    void depositTwice(int amount) { deposit(amount); deposit(amount); }
};

void report(Account a) {                          // object passed by value
    printf("report: balance %d, %d transactions\n", a.getBalance(), a.getTransactions());
}

int total(Account *list, int n) {                 // array of objects
    int i, sum = 0;
    for (i = 0; i < n; i++) sum += list[i].getBalance();
    return sum;
}

class Vector2 {
    double x, y;
public:
    Vector2() { x = 0; y = 0; }
    void set(double a, double b) { x = a; y = b; }
    double dot(Vector2 other);
    void scale(double k) { x *= k; y *= k; }
    double getX() { return x; }
    double getY() { return y; }
};

double Vector2::dot(Vector2 other) { return x * other.x + y * other.y; }

class Counter {
public:
    int value;
    Counter() { value = 10; }
    void tick() { value++; }
};

int main() {
    Account mine;
    mine.deposit(500);
    mine.depositTwice(25);
    bool ok = mine.withdraw(1000);
    bool ok2 = mine.withdraw(50);
    printf("balance %d after %d transactions (%d %d)\n", mine.getBalance(), mine.getTransactions(), ok, ok2);
    report(mine);

    Account savings;
    savings.deposit(1000);
    savings.deposit(1);
    printf("savings %d (%d)\n", savings.getBalance(), savings.getTransactions());

    Account third;
    Account *ptr = &third;                        // methods through a pointer: ->
    ptr->deposit(30);
    printf("account via pointer %d\n", ptr->getBalance());

    Account group[3];
    group[0].deposit(11); group[2].deposit(21);
    printf("group total %d\n", total(group, 3));

    Vector2 u, v, zero;
    u.set(1.5, 2.0);
    v.set(4.0, -1.0);
    u.scale(2);
    printf("dot %.2f, u = (%.1f, %.1f), zero = (%.1f, %.1f)\n", u.dot(v), u.getX(), u.getY(), zero.getX(), zero.getY());

    Counter c[3];                                 // constructor runs for each element
    c[1].tick();
    c[2].tick(); c[2].tick();
    printf("counters %d %d %d\n", c[0].value, c[1].value, c[2].value);
    Counter *pc = c + 2;
    pc->tick();
    printf("through pointer: %d\n", c[2].value);
    return 0;
}
