// Types from declarations, struct / union / class layouts, enums and
// constant expressions.
#include "gen.hpp"
#include <cstring>
#include <functional>

namespace icg {

// value of one character, given as written: a, \n, \0, \x41
static int oneChar(const string& c) {
    if (c.empty()) return 0;
    if (c[0] != '\\') return (unsigned char)c[0];
    switch (c[1]) {
        case 'n': return 10; case 't': return 9; case 'r': return 13;
        case '\\': return 92; case '\'': return 39; case '"': return 34; case 'a': return 7;
        case 'b': return 8; case 'f': return 12; case 'v': return 11; case '?': return 63;
        case 'x': return (int)std::stol(c.substr(2), nullptr, 16);
    }
    if (isdigit((unsigned char)c[1])) return (int)std::stol(c.substr(1), nullptr, 8);
    return (unsigned char)c[1];
}

int charValue(const string& lit) {          // 'a', '\n', and multi-character 'ab' (gcc: 'a' * 256 + 'b')
    string s = lit.substr(1, lit.size() - 2);
    int value = 0;
    for (size_t i = 0; i < s.size(); ) {
        size_t len = 1;
        if (s[i] == '\\' && i + 1 < s.size()) {
            len = 2;
            if (s[i + 1] == 'x') while (i + len < s.size() && isxdigit((unsigned char)s[i + len])) ++len;
            else if (isdigit((unsigned char)s[i + 1])) while (len < 4 && i + len < s.size() && isdigit((unsigned char)s[i + len])) ++len;
        }
        value = (value << 8) | oneChar(s.substr(i, len));
        i += len;
    }
    return value;
}

// characters of a string literal, escape sequences decoded to their spelling
vector<string> stringChars(const string& lit) {
    vector<string> out;
    string s = lit.substr(1, lit.size() - 2);
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {             // \n, and also \x41 and \101 (several digits)
            size_t len = 2;
            if (s[i + 1] == 'x') while (i + len < s.size() && isxdigit((unsigned char)s[i + len])) ++len;
            else if (isdigit((unsigned char)s[i + 1])) while (len < 4 && i + len < s.size() && isdigit((unsigned char)s[i + len])) ++len;
            out.push_back("'" + s.substr(i, len) + "'");
            i += len - 1;
        }
        else if (s[i] == '\'') out.push_back("'\\''");
        else out.push_back("'" + string(1, s[i]) + "'");
    }
    return out;
}

long long parseInt(const string& text) {
    string t = text;
    while (!t.empty() && (t.back() == 'u' || t.back() == 'U' || t.back() == 'l' || t.back() == 'L')) t.pop_back();
    if (t.size() > 2 && (t[1] == 'b' || t[1] == 'B')) return (long long)std::stoull(t.substr(2), nullptr, 2);
    try { return (long long)std::stoull(t, nullptr, 0); }      // stoull: values up to 2^64 - 1
    catch (...) { return 0; }
}

// C type of an integer literal: suffixes u / l / ll, and the value's size
Type* literalType(const string& text) {
    string suffix;
    for (size_t i = text.size(); i > 0 && strchr("uUlL", text[i - 1]); --i) suffix = text[i - 1] + suffix;
    bool isUnsigned = suffix.find_first_of("uU") != string::npos;
    bool isLongLong = suffix.find("ll") != string::npos || suffix.find("LL") != string::npos;
    unsigned long long v = (unsigned long long)parseInt(text);
    bool decimal = !(text.size() > 1 && text[0] == '0');
    Type* t;
    if (isLongLong || v > 0xffffffffULL || (decimal && !isUnsigned && v > 0x7fffffffULL)) t = new Type(Type::LLONG);
    else t = new Type(Type::INT);
    t->isUnsigned = isUnsigned || (t->kind == Type::INT && v > 0x7fffffffULL) || (t->kind == Type::LLONG && v > 0x7fffffffffffffffULL);
    return t;
}


// Type named by a specifier (more than 30 lines): the basic types with
// signed / unsigned / short / long, typedef names and va_list.
Type* typeFromName(const string& v, Node* where) {
    if (v == "int" || v == "signed" || v.empty()) return basic(Type::INT);
    if (v == "unsigned") { Type* t = new Type(Type::INT); t->isUnsigned = true; return t; }
    if (v == "unsigned char") { Type* t = new Type(Type::CHAR); t->isUnsigned = true; return t; }
    if (v == "unsigned short") { Type* t = new Type(Type::SHORT); t->isUnsigned = true; return t; }
    if (v == "unsigned long") { Type* t = new Type(Type::INT); t->isUnsigned = true; return t; }
    if (v == "char")   return basic(Type::CHAR);
    if (v == "short")  return basic(Type::SHORT);
    if (v == "long")   return basic(Type::LONG);
    if (v == "long long") return basic(Type::LLONG);
    if (v == "unsigned long long") { Type* t = new Type(Type::LLONG); t->isUnsigned = true; return t; }
    if (v == "signed char") return basic(Type::CHAR);
    if (v == "float")  return basic(Type::FLOAT);
    if (v == "double") return basic(Type::DOUBLE);
    if (v == "void")   return basic(Type::VOID);
    if (v == "bool")   return basic(Type::BOOL);
    if (v == "FILE") {                                   // file manipulation is not supported
        error(where, "file manipulation ('FILE') is not supported by this compiler");
        return basic(Type::INT);
    }
    if (v == "va_list") return basic(Type::VALIST);
    if (v == "auto")   return nullptr;                    // deduced from initializer
    size_t colon = v.find(':');
    string kind = v.substr(0, colon), name = v.substr(colon + 1);
    if (kind == "enum") return basic(Type::INT);
    if (kind == "struct" || kind == "union" || kind == "class") {
        if (!g_records.count(name)) { Record r; r.kind = kind; r.name = name; g_records[name] = r; }
        return recordType(name);
    }
    if (kind == "name") {
        if (typedefs.count(name)) return typedefs[name];
        if (g_records.count(name)) return recordType(name);
        return basic(Type::INT);                          // enum tag used as a type
    }
    error(where, "unknown type '" + v + "'");
    return basic(Type::INT);
}

Type* typeFromSpec(Node* spec) {
    for (Node* k : spec->kids) {
        if (k->kind == "sdef") defineRecord(k);
        if (k->kind == "edef") defineEnum(k);
    }
    return typeFromName(spec->val, spec);
}

bool specHas(Node* spec, const string& flag) {
    for (Node* k : spec->kids) if (k->kind == "flag" && k->val == flag) return true;
    return false;
}

Node* fnSuffix(Node* dcl) {                                // the "( params )" part of a declarator
    for (size_t i = 1; i < dcl->kids.size(); ++i) if (dcl->kids[i]->kind == "fn") return dcl->kids[i];
    return nullptr;
}

Type* paramType(Node* param) {
    Type* t = applyDeclarator(typeFromSpec(param->kids[0]), param->kids[1]);
    if (t->kind == Type::ARRAY) t = pointerTo(t->base);   // array parameters are pointers
    return t;
}

// base type + "*", "&" + array / function suffixes  ->  full type
Type* applyDeclarator(Type* base, Node* dcl) {
    Type* t = base;
    for (char c : dcl->kids[0]->val) t = (c == '*') ? pointerTo(t) : referenceTo(t);
    vector<Node*> arrays;
    Node* fn = nullptr;
    Node* inner = nullptr;                                // parenthesized part: (*fp)
    for (size_t i = 1; i < dcl->kids.size(); ++i) {
        if (dcl->kids[i]->kind == "arr") arrays.push_back(dcl->kids[i]);
        else if (dcl->kids[i]->kind == "fn") fn = dcl->kids[i];
        else if (dcl->kids[i]->kind == "inner") inner = dcl->kids[i]->kids[0];
    }
    for (auto it = arrays.rbegin(); it != arrays.rend(); ++it) {
        int n = 0;
        if (!(*it)->kids.empty()) {
            bool ok = true;
            n = (int)evalConst((*it)->kids[0], ok);
            if (!ok) error(*it, "array size must be a constant expression");
        }
        t = arrayOf(t, n);
    }
    if (fn) {
        Type* f = new Type(Type::FUNC);
        f->base = t;
        f->variadic = fn->val == "...";
        for (Node* p : fn->kids) {
            Type* pt = paramType(p);
            if (pt->kind == Type::VOID && fn->kids.size() == 1 && p->kids[1]->val.empty()) break;  // f(void)
            f->params.push_back(pt);
        }
        t = f;
    }
    // int (*fp)(int): the suffixes outside the parentheses apply first, then the inner "*"
    if (inner) t = applyDeclarator(t, inner);
    for (Type* p = t; p && (p->kind == Type::PTR || p->kind == Type::ARRAY || p->kind == Type::REF); p = p->base)
        if (p->base && p->base->kind == Type::FUNC) {         // removed from the language
            error(dcl, "function pointers" + (dcl->val.empty() ? string("") : " ('" + dcl->val + "')") +
                       " are not supported by this compiler");
            return basic(Type::INT);
        }
    return t;
}

void defineEnum(Node* edef) {
    long long next = 0;
    for (Node* c : edef->kids[0]->kids) {
        if (!c->kids.empty()) { bool ok = true; next = evalConst(c->kids[0], ok); if (!ok) error(c, "enum value must be constant"); }
        enumConsts[c->val] = next++;
    }
}

bool sameParams(const FuncInfo& a, const FuncInfo& b) {
    if (a.params.size() != b.params.size() || a.variadic != b.variadic) return false;
    for (size_t i = 0; i < a.params.size(); ++i) if (a.params[i]->str() != b.params[i]->str()) return false;
    return true;
}

// short code of a type for overloaded IR names: int -> i, double -> d, char* -> pc
static string mangle(Type* t) {
    switch (t->kind) {
        case Type::BOOL: return "b";   case Type::CHAR: return t->isUnsigned ? "uc" : "c";
        case Type::SHORT: return "s";  case Type::INT: return t->isUnsigned ? "u" : "i";
        case Type::LONG: return "l";   case Type::LLONG: return "x";
        case Type::FLOAT: return "f";  case Type::DOUBLE: return "d";
        case Type::PTR: case Type::ARRAY: return "p" + mangle(t->base);
        case Type::REF: return "r" + mangle(t->base);
        case Type::RECORD: return t->tag;
        default: return "v";
    }
}

// Several functions may share a name if their parameters differ (C++ overloading);
// each then gets its own IR name, e.g. pick_i, pick_d, pick_pc, pick_ii.
void registerFunction(const string& key, const FuncInfo& fi) {
    FuncInfo f = fi;
    if (f.baseIr.empty()) f.baseIr = f.ir;
    auto& set = overloadSets[key];
    for (auto& o : set) if (sameParams(o, f)) { if (set.size() == 1) funcs[key] = o; return; }   // prototype + definition
    set.push_back(f);
    if (set.size() > 1)
        for (auto& o : set) {
            string suffix;
            for (Type* p : o.params) suffix += mangle(p);
            o.ir = o.baseIr + "_" + (suffix.empty() ? "v" : suffix);
        }
    funcs[key] = set[0];
}

// Lays out a struct, union or class (more than 30 lines): field offsets
// with alignment, access labels, anonymous members, and for classes the
// methods and constructors, which are queued for code generation.
void defineRecord(Node* sdef) {
    size_t colon = sdef->val.find(':');
    string kind = sdef->val.substr(0, colon), name = sdef->val.substr(colon + 1);
    if (sdef->kids.size() > 1 && sdef->kids[1] && sdef->kids[1]->kind == "inherit") {
        error(sdef, "inheritance ('" + name + " : " + sdef->kids[1]->val + "') is not supported by this compiler");
        return;
    }
    Record& r = g_records[name];
    if (r.complete) return;
    r.kind = kind; r.name = name;
    string access = (kind == "class") ? "private" : "public";
    int off = 0;

    for (Node* m : sdef->kids[0]->kids) {
        if (m->kind == "access") { access = m->val; continue; }
        if (m->kind == "friend" || m->kind == "friendclass") {   // removed from the language
            error(m, "friend functions and friend classes are not supported by this compiler");
            continue;
        }
        if (m->kind == "decl") {
            Type* base = typeFromSpec(m->kids[0]);
            if (specHas(m->kids[0], "static")) {           // removed from the language
                error(m, "static class members are not supported by this compiler");
                continue;
            }
            if (!m->kid(1)) {
                // struct { int a; char b[4]; };  inside a struct: an anonymous member whose
                // fields are reached directly (C11)
                if (base && base->kind == Type::RECORD && base->tag.rfind("__anon", 0) == 0) {
                    Field f; f.name = "<anon>"; f.type = base; f.access = access;
                    if (kind == "union") f.offset = 0;
                    else { off = alignUp(off, alignOf(base)); f.offset = off; off += sizeOf(base); }
                    r.align = std::max(r.align, alignOf(base));
                    if (kind == "union") r.size = std::max(r.size, sizeOf(base));
                    r.fields.push_back(f);
                }
                continue;                                   // otherwise e.g. a nested enum with no variables
            }
            for (Node* init : m->kid(1)->kids) {
                Node* dcl = init->kids[0];
                Type* t = applyDeclarator(base, dcl);
                if (t->kind == Type::FUNC) {               // method prototype; body defined outside
                    FuncInfo fi; fi.ir = name + "." + dcl->val; fi.ret = t->base; fi.params = t->params;
                    fi.variadic = t->variadic; fi.isMethod = true;
                    registerFunction(name + "::" + dcl->val, fi);
                    continue;
                }
                Field f; f.name = dcl->val; f.type = t; f.access = access;
                if (kind == "union") f.offset = 0;
                else { off = alignUp(off, alignOf(t)); f.offset = off; off += sizeOf(t); }
                r.align = std::max(r.align, alignOf(t));
                if (kind == "union") r.size = std::max(r.size, sizeOf(t));
                r.fields.push_back(f);
            }
        } else if (m->kind == "func") {
            Node* dcl = m->kids[1];
            Type* t = applyDeclarator(typeFromSpec(m->kids[0]), dcl);
            if (specHas(m->kids[0], "static")) {           // removed from the language
                error(m, "static class members are not supported by this compiler");
                continue;
            }
            FuncInfo fi; fi.ir = name + "." + dcl->val; fi.ret = t->kind == Type::FUNC ? t->base : t;
            if (t->kind == Type::FUNC) { fi.params = t->params; fi.variadic = t->variadic; }
            fi.isMethod = true;
            registerFunction(name + "::" + dcl->val, fi);
            r.methods.push_back(dcl->val);
            pending.push_back({m->kids[0], dcl, m->kids[2], name, "", nullptr});
        } else if (m->kind == "dtor") {
            error(m, "destructors ('~" + name + "') are not supported by this compiler");
        } else if (m->kind == "ctor") {                    // only a default constructor: Point() { ... }
            if (!m->kids[0]->kids.empty()) {
                error(m, "constructors with arguments are not supported by this compiler (only " + name + "())");
                continue;
            }
            if (m->kid(2)) {
                error(m, "constructor initializer lists are not supported by this compiler");
                continue;
            }
            if (r.hasCtor) { error(m, name + " has two constructors"); continue; }
            FuncInfo fi; fi.ir = name + "." + name; fi.ret = basic(Type::VOID); fi.isMethod = true;
            registerFunction(name + "::" + name + "/0", fi);
            r.ctors.push_back(fi.ir);
            r.hasCtor = true;
            pending.push_back({nullptr, nullptr, m->kids[1], name, name, m->kids[0]});
        }
    }
    if (kind != "union") r.size = alignUp(off, r.align);
    if (r.size == 0) r.size = 1;
    r.complete = true;
}

// Value of a constant expression (more than 30 lines): literals, enum
// constants, sizeof, casts and the arithmetic, relational and logical
// operators. ok = false when the expression is not constant.
long long evalConst(Node* e, bool& ok) {
    if (!e) { ok = false; return 0; }
    const string& k = e->kind;
    if (k == "num") return parseInt(e->val);
    if (k == "chr") return charValue(e->val);
    if (k == "id") {
        if (enumConsts.count(e->val)) return enumConsts[e->val];
        ok = false; return 0;
    }
    if (k == "neg") return -evalConst(e->kids[0], ok);
    if (k == "bnot") return ~evalConst(e->kids[0], ok);
    if (k == "not") return !evalConst(e->kids[0], ok);
    if (k == "sizeoft") {
        Node* tn = e->kids[0];
        return sizeOf(applyDeclarator(typeFromSpec(tn->kids[0]), mk("dcl", "", {tn->kids[1]})));
    }
    if (k == "bin" || k == "rel" || k == "and" || k == "or") {
        long long a = evalConst(e->kids[0], ok), b = evalConst(e->kids[1], ok);
        const string& op = e->val;
        static const std::map<string, std::function<long long(long long, long long)>> ops = {
            {"+", [](long long x, long long y) { return x + y; }},  {"-", [](long long x, long long y) { return x - y; }},
            {"*", [](long long x, long long y) { return x * y; }},  {"/", [](long long x, long long y) { return y ? x / y : 0; }},
            {"%", [](long long x, long long y) { return y ? x % y : 0; }}, {"<<", [](long long x, long long y) { return x << y; }},
            {">>", [](long long x, long long y) { return x >> y; }}, {"&", [](long long x, long long y) { return x & y; }},
            {"|", [](long long x, long long y) { return x | y; }},  {"^", [](long long x, long long y) { return x ^ y; }},
            {"<", [](long long x, long long y) { return (long long)(x < y); }},  {">", [](long long x, long long y) { return (long long)(x > y); }},
            {"<=", [](long long x, long long y) { return (long long)(x <= y); }}, {">=", [](long long x, long long y) { return (long long)(x >= y); }},
            {"==", [](long long x, long long y) { return (long long)(x == y); }}, {"!=", [](long long x, long long y) { return (long long)(x != y); }},
            {"&&", [](long long x, long long y) { return (long long)(x && y); }}, {"||", [](long long x, long long y) { return (long long)(x || y); }}};
        auto it = ops.find(op);
        if (it != ops.end()) return it->second(a, b);
    }
    if (k == "ternary") { long long c = evalConst(e->kids[0], ok); return c ? evalConst(e->kids[1], ok) : evalConst(e->kids[2], ok); }
    ok = false;
    return 0;
}

} // namespace icg
