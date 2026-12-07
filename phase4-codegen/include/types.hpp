#ifndef TYPES_HPP
#define TYPES_HPP

#include <string>
#include <vector>
#include <set>
#include <map>

// Types of the source language, with sizes for a 32-bit target (MIPS).
struct Type {
    enum Kind { VOID, BOOL, CHAR, SHORT, INT, LONG, LLONG, FLOAT, DOUBLE,
                PTR, REF, ARRAY, RECORD, FUNC, FILE_T, VALIST } kind;
    Type* base = nullptr;          // PTR / REF / ARRAY element / FUNC return
    int length = 0;                // ARRAY element count
    std::string tag;               // RECORD name ("Point")
    std::vector<Type*> params;     // FUNC parameters
    bool variadic = false;         // FUNC with "..."
    bool isUnsigned = false;

    explicit Type(Kind k) : kind(k) {}

    bool isInteger() const { return kind == BOOL || kind == CHAR || kind == SHORT || kind == INT || kind == LONG || kind == LLONG; }
    bool isFloat() const { return kind == FLOAT || kind == DOUBLE; }
    bool isArith() const { return isInteger() || isFloat(); }
    bool isPointer() const { return kind == PTR; }
    bool isRecord() const { return kind == RECORD; }
    bool isArray() const { return kind == ARRAY; }
    std::string str() const;
};

Type* basic(Type::Kind k);
Type* pointerTo(Type* t);
Type* referenceTo(Type* t);
Type* arrayOf(Type* t, int n);
Type* recordType(const std::string& tag);

// Layout of a struct / union / class.
struct Field {
    std::string name;
    Type* type;
    int offset;
    std::string access;            // public / private / protected
};

struct Record {
    std::string kind;              // "struct", "union", "class"
    std::string name;
    std::vector<Field> fields;
    int size = 0;
    int align = 1;
    bool complete = false;
    bool hasCtor = false;
    std::vector<std::string> ctors;      // IR names of the constructors
    std::vector<std::string> methods;   // method names, in declaration order
    const Field* find(const std::string& f) const {
        for (auto& x : fields) if (x.name == f) return &x;
        return nullptr;
    }
};

extern std::map<std::string, Record> g_records;

// member `name` of r, searching inside anonymous members too; offset is from the start of r
const Field* findMember(const Record& r, const std::string& name, int& offset);

int sizeOf(Type* t);
int alignOf(Type* t);

#endif
