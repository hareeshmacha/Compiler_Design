#include "types.hpp"

std::map<std::string, Record> g_records;

Type* basic(Type::Kind k) {
    static std::map<int, Type*> cache;
    if (!cache.count(k)) cache[k] = new Type(k);
    return cache[k];
}

Type* pointerTo(Type* t)   { Type* p = new Type(Type::PTR); p->base = t; return p; }
Type* referenceTo(Type* t) { Type* p = new Type(Type::REF); p->base = t; return p; }
Type* arrayOf(Type* t, int n) { Type* a = new Type(Type::ARRAY); a->base = t; a->length = n; return a; }
Type* recordType(const std::string& tag) { Type* r = new Type(Type::RECORD); r->tag = tag; return r; }

// Spelling of a type as in C (more than 30 lines): int, unsigned char*,
// int[3][4], struct P, int (*)(int, int) ...
std::string Type::str() const {
    switch (kind) {
        case VOID:   return "void";
        case BOOL:   return "bool";
        case CHAR:   return isUnsigned ? "unsigned char" : "char";
        case SHORT:  return isUnsigned ? "unsigned short" : "short";
        case INT:    return isUnsigned ? "unsigned int" : "int";
        case LONG:   return "long";
        case LLONG:  return isUnsigned ? "unsigned long long" : "long long";
        case FLOAT:  return "float";
        case DOUBLE: return "double";
        case FILE_T: return "FILE";
        case VALIST: return "va_list";
        case PTR:
            if (base->kind == FUNC) {                       // int (*)(int, int)
                std::string f = base->str();
                size_t paren = f.find('(');
                return f.substr(0, paren) + " (*)" + f.substr(paren);
            }
            return base->str() + "*";
        case REF:    return base->str() + "&";
        case RECORD: {
            auto it = g_records.find(tag);
            std::string k = it != g_records.end() ? it->second.kind : "struct";
            std::string n = tag.rfind("__anon", 0) == 0 ? "<anonymous>" : tag;
            return k + " " + n;
        }
        case ARRAY: {
            // int[3][4]: collect all dimensions after the element type
            const Type* t = this;
            std::string dims;
            while (t->kind == ARRAY) { dims += "[" + std::to_string(t->length) + "]"; t = t->base; }
            return t->str() + dims;
        }
        case FUNC: {
            std::string s = base->str() + "(";
            for (size_t i = 0; i < params.size(); ++i) s += (i ? ", " : "") + params[i]->str();
            if (variadic) s += params.empty() ? "..." : ", ...";
            return s + ")";
        }
    }
    return "?";
}

int sizeOf(Type* t) {
    switch (t->kind) {
        case Type::VOID:   return 1;
        case Type::BOOL:   return 1;
        case Type::CHAR:   return 1;
        case Type::SHORT:  return 2;
        case Type::INT:    return 4;
        case Type::LONG:   return 4;   // 32-bit target
        case Type::LLONG:  return 8;   // long long is 64-bit
        case Type::FLOAT:  return 4;
        case Type::DOUBLE: return 8;
        case Type::PTR: case Type::REF: case Type::VALIST: case Type::FUNC: return 4;
        case Type::FILE_T: return 4;
        case Type::ARRAY:  return t->length * sizeOf(t->base);
        case Type::RECORD: {
            auto it = g_records.find(t->tag);
            return it == g_records.end() ? 0 : it->second.size;
        }
    }
    return 4;
}

int alignOf(Type* t) {
    if (t->kind == Type::ARRAY) return alignOf(t->base);
    if (t->kind == Type::RECORD) {
        auto it = g_records.find(t->tag);
        return it == g_records.end() ? 4 : it->second.align;
    }
    int s = sizeOf(t);
    return s > 8 ? 8 : s;
}

const Field* findMember(const Record& r, const std::string& name, int& offset) {
    for (auto& f : r.fields) {
        if (f.name == name) { offset = f.offset; return &f; }
        if (f.name == "<anon>" && f.type->kind == Type::RECORD) {
            auto it = g_records.find(f.type->tag);
            int inner = 0;
            if (it != g_records.end())
                if (const Field* g = findMember(it->second, name, inner)) { offset = f.offset + inner; return g; }
        }
    }
    return nullptr;
}
