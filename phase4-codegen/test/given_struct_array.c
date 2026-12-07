#include <stdio.h>

// Nested struct (inner)
struct Address {
    char city[20];
    int pincode;
};

// Main struct containing inner struct
struct Student {
    int roll;
    char name[20];
    float marks;
    struct Address addr;   // struct inside struct
};

int main() {
    // Array of struct Student
    struct Student s[3] = {
        {1, "Ram", 85.5, {"Lucknow", 226001}},
        {2, "Shyam", 90.0, {"Kanpur", 208001}},
        {3, "Geeta", 78.3, {"Varanasi", 221001}}
    };

    for (int i = 0; i < 3; i++) {
        printf("Roll: %d\n", s[i].roll);
        printf("Name: %s\n", s[i].name);
        printf("Marks: %.2f\n", s[i].marks);
        printf("City: %s\n", s[i].addr.city);
        printf("Pincode: %d\n", s[i].addr.pincode);
        printf("-------------------------\n");
    }

    return 0;
}

