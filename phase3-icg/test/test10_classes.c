// test10_classes.c : classes -- private / public members, methods, this,
// a default constructor, methods defined outside the class with ::,
// const methods, objects passed to functions, pointers to objects,
// arrays of objects
class Account {
private:
    int balance;
    int deposits;
public:
    Account() {                       // default constructor
        balance = 0;
        deposits = 0;
    }
    void deposit(int amount) {
        if (amount > 0) {
            balance = balance + amount;
            deposits++;
        }
    }
    int getBalance() const {          // const method
        return this->balance;
    }
    int getDeposits() const { return deposits; }
    void depositTwice(int amount) {
        deposit(amount);              // method calling a method
        deposit(amount);
    }
};

int total(Account *list, int n) {     // array of objects passed to a function
    int i, sum = 0;
    for (i = 0; i < n; i++) sum = sum + list[i].getBalance();
    return sum;
}

class Point {
    int x, y;
public:
    Point() { x = 0; y = 0; }
    void set(int a, int b) { x = a; y = b; }
    int sum();                        // defined outside the class
};

int Point::sum() { return x + y; }

int main() {
    Account mine;                     // constructor runs here
    mine.deposit(100);
    mine.depositTwice(50);

    Account other;
    other.deposit(30);
    int sum = mine.getBalance() + other.getBalance();

    Point origin;
    Point p;
    p.set(3, 4);
    Point *q = &p;
    Account several[2];               // constructor runs for each element
    several[1].deposit(7);
    sum = sum + origin.sum() + q->sum() + several[1].getBalance();
    sum = sum + mine.getDeposits() + total(several, 2);
    return sum;
}
