// Expressions: each returns the place holding its value. Boolean
// expressions used for control flow become jumps with true / false lists.
#include "gen.hpp"
#include <set>

namespace icg {

Val materialize(Node* e) {               // boolean expression used as a value: 0 or 1
    BoolCode b = genCond(e);
    string t = newTemp(basic(Type::INT));
    Q->backpatch(b.truelist, Q->nextInstr());
    Q->emit("=", "1", "", t);
    int j = Q->emitJump("goto");
    Q->backpatch(b.falselist, Q->nextInstr());
    Q->emit("=", "0", "", t);
    Q->at(j).target = Q->nextInstr();
    Val r; r.place = t; r.type = basic(Type::INT);
    return r;
}

Type* typeName(Node* tn) {
    return applyDeclarator(typeFromSpec(tn->kids[0]), mk("dcl", "", {tn->kids[1]}));
}


// Can a value of v's type be stored into `to`? Reports an error when not.
void checkAssignable(Type* to, const Val& v, Node* where, const string& what) {
    if (!to || !v.type) return;
    if (to->kind == Type::REF) to = to->base;
    Type* from = v.type;
    auto bad = [&](const string& why) { error(where, what + ": " + why); };
    if (from->kind == Type::VOID) { bad("a void value cannot be used"); return; }
    if (to->kind == Type::ARRAY) { bad("an array cannot be assigned to"); return; }
    if (to->isArith() || to->kind == Type::BOOL) {
        if (from->isArith()) return;
        if (from->kind == Type::PTR && to->kind == Type::BOOL) return;
        if (from->kind == Type::PTR) bad("cannot store a pointer (" + from->str() + ") in " + to->str() + " without a cast");
        else bad("cannot convert " + from->str() + " to " + to->str());
        return;
    }
    if (to->kind == Type::PTR) {
        if (from->kind == Type::PTR) return;
        if (from->isInteger() && v.isConst && v.value == 0) return;   // NULL / 0
        bad("cannot store " + from->str() + " in pointer " + to->str() + " without a cast");
        return;
    }
    if (to->kind == Type::RECORD) {
        if (from->kind != Type::RECORD || from->tag != to->tag) bad("cannot convert " + from->str() + " to " + to->str());
        return;
    }
}

Val assignTo(const LValue& lv, Val v, Node* where) {
    Type* target = lv.type;
    checkAssignable(target, v, where, "invalid assignment");
    v = convert(v, target);
    storeValue(lv, v);
    return v;
}

// const int K = 4;  K = 5;  -> error
void checkNotConst(Node* target, Node* where) {
    if (target->kind != "id") return;
    const Sym* s = lookup(target->val);
    if (s && s->isConst) error(where, "assignment of read-only variable '" + target->val + "'");
}

Val incDec(Node* e, bool inc, bool post) {
    if (!isLValueNode(e->kids[0])) {
        error(e, string("lvalue required as ") + (inc ? "increment" : "decrement") + " operand");
        return constant(0);
    }
    checkNotConst(e->kids[0], e);
    LValue lv = genLValue(e->kids[0]);
    Val old = loadValue(lv);
    Val result = old;
    if (post && lv.kind == LValue::VAR) {                   // keep the old value before updating
        result.place = newTemp(old.type);
        Q->emit("=", old.place, "", result.place);
    }
    int step = lv.type->kind == Type::PTR ? sizeOf(lv.type->base) : 1;
    Val nv; nv.type = lv.type; nv.place = newTemp(lv.type);
    Q->emit(inc ? "+" : "-", old.place, lv.type->isFloat() ? std::to_string(step) + ".0" : std::to_string(step), nv.place);
    storeValue(lv, nv);
    return post ? result : nv;
}

// type of an expression, found by generating it and then discarding the code
Type* peekType(Node* e) {
    size_t n = Q->code.size(), ns = F->syms.size(), ne = errors.size();
    int tc = tempCount, fo = frameOffset;
    Type* t = genExpr(e).type;
    Q->code.resize(n); F->syms.resize(ns); errors.resize(ne);
    tempCount = tc; frameOffset = fo;
    return t;
}

// Translates an expression and returns the place holding its value (more
// than 30 lines: one case per kind of expression node - literals, names,
// operators, assignments, ++/--, ?:, casts, sizeof, calls and the va_
// macros). Boolean operators are delegated to genCond.
Val genExpr(Node* e) {
    const string& k = e->kind;
    if (k == "num") {
        Type* t = literalType(e->val);
        Val v = constant(parseInt(e->val), t);
        v.place = (t->isUnsigned && t->kind == Type::LLONG) ? std::to_string((unsigned long long)v.value) : std::to_string(v.value);
        return v;
    }
    if (k == "chr") {
        if (stringChars(e->val).size() > 1) return constant(charValue(e->val));   // 'ab' is an int
        Val v = constant(charValue(e->val), basic(Type::CHAR));
        v.place = e->val;
        return v;
    }
    if (k == "fnum") {
        Val v; v.place = e->val;
        bool f = !e->val.empty() && (e->val.back() == 'f' || e->val.back() == 'F');
        if (f) v.place.pop_back();
        v.type = basic(f ? Type::FLOAT : Type::DOUBLE);
        return v;
    }
    if (k == "str") { Val v; v.place = e->val; v.type = pointerTo(basic(Type::CHAR)); return v; }
    if (k == "id") {
        if (enumConsts.count(e->val) && !lookup(e->val)) return constant(enumConsts[e->val]);
        if (e->val == "NULL" && !lookup(e->val)) return constant(0, pointerTo(basic(Type::VOID)));
        if (!lookup(e->val) && funcs.count(e->val)) {           // a function name used as a value
            error(e, "'" + e->val + "' is a function: function pointers are not supported by this compiler");
            return constant(0);
        }
        return loadValue(genLValue(e));
    }
    if (k == "deref") {
        Val p = genExpr(e->kids[0]);
        if (p.type->kind != Type::PTR) { error(e, "'*' applied to a non-pointer"); return p; }
        return loadValue({LValue::DEREF, p.place, "", p.type->base});
    }
    if (k == "index" || k == "dot" || k == "arrow") return loadValue(genLValue(e));
    if (k == "scope") {                                    // Box::count: static class members are not supported
        error(e, "'" + e->kids[0]->val + "::" + e->val + "': static class members are not supported by this compiler");
        return constant(0);
    }
    if (k == "bin") {
        Val a = genExpr(e->kids[0]);                // left operand first
        Val b = genExpr(e->kids[1]);
        return arith(e->val, a, b, e);
    }
    if (k == "rel" || k == "and" || k == "or" || k == "not") return materialize(e);
    if (k == "neg" || k == "bnot") {
        Val a = genExpr(e->kids[0]);
        if (a.isConst && k == "neg") return constant(-a.value, a.type);
        // integer promotion: char / short / bool become int; long long and unsigned stay
        Type* t = (a.type->isFloat() || a.type->kind == Type::LLONG || (a.type->kind == Type::INT && a.type->isUnsigned))
                      ? a.type : basic(Type::INT);
        a = convert(a, t);
        Val r; r.type = t; r.place = newTemp(t);
        Q->emit(k == "neg" ? "uminus" : "~", a.place, "", r.place);
        return r;
    }
    if (k == "addr") {
        Node* a = e->kids[0];
        if (a->kind == "id" && !lookup(a->val) && funcs.count(a->val)) {   // &function
            error(e, "'&" + a->val + "': function pointers are not supported by this compiler");
            return constant(0);
        }
        return addressOf(genLValue(a));
    }
    if (k == "assign") {
        checkNotConst(e->kids[0], e);
        LValue lv = genLValue(e->kids[0]);
        if (e->val == "=") return assignTo(lv, genExpr(e->kids[1]), e);
        string op = e->val.substr(0, e->val.size() - 1);       // "+=" -> "+"
        Val cur = loadValue(lv);
        Val rhs = genExpr(e->kids[1]);
        Val r = arith(op, cur, rhs, e);
        return assignTo(lv, r, e);
    }
    if (k == "preinc")  return incDec(e, true, false);
    if (k == "predec")  return incDec(e, false, false);
    if (k == "postinc") return incDec(e, true, true);
    if (k == "postdec") return incDec(e, false, true);
    if (k == "comma") { genExpr(e->kids[0]); return genExpr(e->kids[1]); }
    if (k == "ternary") {
        // result type: the common type of both branches (c ? 1 : 2.5 is a double)
        Type* ta = peekType(e->kids[1]);
        Type* tb = peekType(e->kids[2]);
        Type* rt = (ta->isArith() && tb->isArith()) ? commonType(ta, tb) : ta;
        if (ta->isArith() && tb->isArith() && ta->kind == tb->kind) rt = ta;
        BoolCode b = genCond(e->kids[0]);
        Q->backpatch(b.truelist, Q->nextInstr());
        Val a = convert(genExpr(e->kids[1]), rt);
        string t = newTemp(rt);
        Q->emit("=", a.place, "", t);
        int j = Q->emitJump("goto");
        Q->backpatch(b.falselist, Q->nextInstr());
        Val c = convert(genExpr(e->kids[2]), rt);
        Q->emit("=", c.place, "", t);
        Q->at(j).target = Q->nextInstr();
        Val r; r.place = t; r.type = rt;
        return r;
    }
    if (k == "cast") return convert(genExpr(e->kids[1]), typeName(e->kids[0]), true);
    if (k == "sizeoft") return constant(sizeOf(typeName(e->kids[0])));
    if (k == "sizeofe") {
        Node* a = e->kids[0];
        if (a->kind == "id" && lookup(a->val)) return constant(sizeOf(lookup(a->val)->type));
        // only the type is needed: generate, then discard the code and its temporaries
        size_t n = Q->code.size(), ns = F->syms.size();
        int tc = tempCount, fo = frameOffset;
        Type* t = isLValueNode(a) ? genLValue(a).type : genExpr(a).type;
        Q->code.resize(n); F->syms.resize(ns);
        tempCount = tc; frameOffset = fo;
        return constant(sizeOf(t));
    }
    if (k == "call" || k == "builtin") {
        Val v = genCall(e);
        if (v.type && v.type->kind == Type::REF) return loadValue({LValue::DEREF, v.place, "", v.type->base});
        return v;
    }
    if (k == "new" || k == "newarr" || k == "delete") {        // removed from the language
        error(e, string("'") + (k == "delete" ? "delete" : "new") + "' is not supported by this compiler; use "
                 + (k == "delete" ? "free" : "malloc / calloc"));
        return constant(0);
    }
    if (k == "vastart") {
        Node* args = e->kids[0];
        if (args->kids.size() != 2) { error(e, "va_start needs two arguments"); return constant(0); }
        LValue ap = genLValue(args->kids[0]);
        Q->emit("vastart", ap.base, args->kids[1]->val);
        Val r; r.type = basic(Type::VOID); return r;
    }
    if (k == "vaend") {
        Node* args = e->kids[0];
        if (args->kids.empty()) { error(e, "va_end needs an argument"); return constant(0); }
        LValue ap = genLValue(args->kids[0]);
        Q->emit("vaend", ap.base);
        Val r; r.type = basic(Type::VOID); return r;
    }
    if (k == "vaarg") {
        LValue ap = genLValue(e->kids[0]);
        Type* t = typeName(e->kids[1]);
        Val r; r.type = t; r.place = newTemp(t);
        Q->emit("vaarg", ap.base, t->str(), r.place);
        typed(t);
        return r;
    }
    error(e, "cannot translate expression '" + k + "'");
    return constant(0);
}

// Standard library functions that may be called without a declaration
// (their headers are not read). Arguments are not counted for these.
FuncInfo* libraryFunction(const string& name) {
    static std::map<string, FuncInfo> lib;
    if (lib.empty()) {
        Type* i = basic(Type::INT);
        Type* d = basic(Type::DOUBLE);
        Type* str = pointerTo(basic(Type::CHAR));
        Type* vp = pointerTo(basic(Type::VOID));
        const std::map<string, Type*> table = {
            {"strlen", i}, {"strcmp", i}, {"strncmp", i}, {"strcpy", str}, {"strncpy", str},
            {"strcat", str}, {"strncat", str}, {"strchr", str}, {"strstr", str}, {"strrev", str},
            {"memset", vp}, {"memcpy", vp}, {"memcmp", i},
            {"abs", i}, {"atoi", i}, {"atof", d}, {"rand", i}, {"srand", basic(Type::VOID)},
            {"exit", basic(Type::VOID)}, {"system", i},
            {"sqrt", d}, {"pow", d}, {"fabs", d}, {"floor", d}, {"ceil", d}, {"sin", d}, {"cos", d},
            {"exp", d}, {"log", d},
            {"putchar", i}, {"getchar", i}, {"puts", i}, {"gets", str}, {"sprintf", i}, {"sscanf", i},
            {"toupper", i}, {"tolower", i}, {"isdigit", i}, {"isalpha", i}, {"isalnum", i},
            {"isspace", i}, {"isupper", i}, {"islower", i}};
        for (auto& [n, ret] : table) {
            FuncInfo f; f.ir = n; f.ret = ret; f.variadic = true;
            lib[n] = f;
        }
        // math functions take doubles: pow(2, 10) passes 2.0 and 10.0 (as with <math.h>)
        for (const char* n : {"sqrt", "fabs", "floor", "ceil", "sin", "cos", "exp", "log"}) {
            lib[n].params = {d}; lib[n].variadic = false;
        }
        lib["pow"].params = {d, d}; lib["pow"].variadic = false;
        for (const char* n : {"abs", "toupper", "tolower", "isdigit", "isalpha", "isalnum", "isspace",
                              "isupper", "islower", "putchar", "srand", "exit"}) {
            lib[n].params = {i}; lib[n].variadic = false;
        }
    }
    auto it = lib.find(name);
    return it == lib.end() ? nullptr : &it->second;
}

// ---- overloading: choose the function whose parameters fit the arguments best

// cost of passing an argument of type a to a parameter of type p:
// 0 exact, 1 promotion, 2 conversion, 100 not possible
static int conversionCost(Type* p, Type* a) {
    if (p->kind == Type::REF) p = p->base;
    if (a->kind == Type::REF) a = a->base;
    if (a->kind == Type::ARRAY) a = pointerTo(a->base);
    if (p->str() == a->str()) return 0;
    if (p->isArith() && a->isArith()) {
        bool promotion = (p->kind == Type::INT && !p->isUnsigned &&
                          (a->kind == Type::CHAR || a->kind == Type::SHORT || a->kind == Type::BOOL)) ||
                         (p->kind == Type::DOUBLE && a->kind == Type::FLOAT);
        return promotion ? 1 : 2;
    }
    if (p->kind == Type::PTR && a->kind == Type::PTR) {
        if (p->base->kind == Type::VOID || a->base->kind == Type::VOID) return 2;
        return p->base->str() == a->base->str() ? 0 : 100;
    }
    if (p->kind == Type::BOOL && a->kind == Type::PTR) return 2;
    if (p->kind == Type::RECORD && a->kind == Type::RECORD) return p->tag == a->tag ? 0 : 100;
    return 100;
}

FuncInfo* resolveCall(const string& key, const vector<Node*>& args, Node* where) {
    auto it = overloadSets.find(key);
    if (it == overloadSets.end() || it->second.size() <= 1) return &funcs[key];
    vector<Type*> argTypes;
    for (Node* a : args) argTypes.push_back(peekType(a));
    FuncInfo* best = nullptr;
    int bestCost = 1 << 30;
    bool ambiguous = false;
    for (auto& f : it->second) {
        if (args.size() < f.params.size() || (args.size() > f.params.size() && !f.variadic)) continue;
        int cost = 0;
        for (size_t i = 0; i < f.params.size(); ++i) cost += conversionCost(f.params[i], argTypes[i]);
        if (cost >= 100) continue;
        if (cost < bestCost) { best = &f; bestCost = cost; ambiguous = false; }
        else if (cost == bestCost) ambiguous = true;
    }
    if (!best) { error(where, "no version of '" + key + "' matches these arguments"); return &it->second[0]; }
    if (ambiguous) error(where, "call of overloaded '" + key + "' is ambiguous");
    return best;
}

// ---- references

// address of something a reference can bind to: a variable, an element, c ? a : b,
// a call returning a reference; for a const reference also any value (stored in a temporary)
Val addressOfExpr(Node* e, bool allowTemp) {
    if (e->kind == "ternary" && isLValueNode(e->kids[1]) && isLValueNode(e->kids[2])) {
        BoolCode b = genCond(e->kids[0]);
        Q->backpatch(b.truelist, Q->nextInstr());
        Val x = addressOf(genLValue(e->kids[1]));
        string t = newTemp(x.type);
        Q->emit("=", x.place, "", t);
        int j = Q->emitJump("goto");
        Q->backpatch(b.falselist, Q->nextInstr());
        Val y = addressOf(genLValue(e->kids[2]));
        Q->emit("=", y.place, "", t);
        Q->at(j).target = Q->nextInstr();
        Val r; r.place = t; r.type = x.type;
        return r;
    }
    if (isLValueNode(e)) return addressOf(genLValue(e));
    if (allowTemp) {
        Val v = genExpr(e);
        string t = newTemp(v.type);
        Q->emit("=", v.place, "", t);
        Val r; r.type = pointerTo(v.type); r.place = newTemp(r.type);
        Q->emit("addr", t, "", r.place);
        return r;
    }
    error(e, "a reference needs a variable, not a temporary value");
    return constant(0);
}

// argument for a reference parameter: the variable's address, or for a value
// (or a different type) a temporary holding the converted value
Val bindReference(Type* refType, Node* arg) {
    Type* base = refType->base;
    if (isLValueNode(arg) || arg->kind == "ternary") {
        Type* at = peekType(arg);
        if (at->str() == base->str() || at->kind == Type::ARRAY || base->kind == Type::RECORD)
            return addressOfExpr(arg, false);
    }
    Val v = convert(genExpr(arg), base);
    string t = newTemp(base);
    Q->emit("=", v.place, "", t);
    Val r; r.type = pointerTo(base); r.place = newTemp(r.type);
    Q->emit("addr", t, "", r.place);
    return r;
}

// Calls: arguments are evaluated first (they may contain calls themselves),
// then passed with "param" left to right, then "call f, n".
Val genCall(Node* e) {
    vector<Node*> argNodes;
    string target;
    FuncInfo* fi = nullptr;
    vector<Val> args;

    if (e->kind == "builtin") {
        target = e->val;
        static const std::set<string> fileFunctions = {"fopen", "fclose", "fread", "fwrite", "fprintf",
                                                       "fscanf", "fgets", "fputs", "feof"};
        if (fileFunctions.count(target)) {                     // removed from the language
            error(e, "file manipulation ('" + target + "') is not supported by this compiler");
            return constant(0);
        }
        for (Node* a : e->kids[0]->kids) argNodes.push_back(a);
    } else {
        Node* f = e->kids[0];
        for (Node* a : e->kids[1]->kids) argNodes.push_back(a);
        if (f->kind == "id" && !lookup(f->val)) {
            if (!curClass.empty() && funcs.count(curClass + "::" + f->val)) {   // method called from a method
                fi = resolveCall(curClass + "::" + f->val, argNodes, f);
                target = fi->ir;
                Val self; self.place = "this"; self.type = pointerTo(recordType(curClass));
                args.push_back(self);
            } else if (funcs.count(f->val)) {
                fi = resolveCall(f->val, argNodes, f);
                target = fi->ir;
            } else if (FuncInfo* lib = libraryFunction(f->val)) {    // strlen, abs, ... (C library)
                fi = lib;
                target = f->val;
            } else {
                error(f, "function '" + f->val + "' was not declared");
                target = f->val;
            }
        } else if (f->kind == "dot" || f->kind == "arrow") {       // obj.method() / ptr->method()
            Val self;
            Type* objType = nullptr;
            if (f->kind == "dot" && isLValueNode(f->kids[0])) {
                LValue obj = genLValue(f->kids[0]);
                objType = obj.type;
                self = addressOf(obj);
            } else if (f->kind == "dot") {                        // make().get(): object in a temporary
                Val v = genExpr(f->kids[0]);
                objType = v.type;
                self = addressOf(makeVar(v.place, v.type));
            } else {
                self = genExpr(f->kids[0]);
                objType = self.type->kind == Type::PTR ? self.type->base : nullptr;
            }
            const Record* rec = recordOf(objType);
            if (!rec || !funcs.count(rec->name + "::" + f->val)) {
                error(f, "no method named '" + f->val + "'");
                return constant(0);
            }
            fi = resolveCall(rec->name + "::" + f->val, argNodes, f);
            target = fi->ir;
            args.push_back(self);
        } else {                                                   // (*fp)(x), a[i](x), ...
            error(f, "called object is not a function");
            return constant(0);
        }
    }

    size_t firstUser = args.size();
    for (size_t i = 0; i < argNodes.size(); ++i) {
        Type* pt = nullptr;
        if (fi && i < fi->params.size()) pt = fi->params[i];
        if (pt && pt->kind == Type::REF) { args.push_back(bindReference(pt, argNodes[i])); continue; }
        Val v = genExpr(argNodes[i]);
        if (pt) {
            checkAssignable(pt, v, argNodes[i], "argument " + std::to_string(i + 1) + " of '" + target + "'");
            v = convert(v, pt);
        }
        else if (v.type->kind == Type::FLOAT) v = convert(v, basic(Type::DOUBLE));   // default promotion
        args.push_back(v);
    }
    if (fi && !fi->variadic && argNodes.size() != fi->params.size())
        error(e, "'" + target + "' expects " + std::to_string(fi->params.size()) + " argument(s), " +
                 std::to_string(argNodes.size()) + " given");
    if (fi && fi->variadic && argNodes.size() < fi->params.size())
        error(e, "too few arguments to '" + target + "'");
    (void)firstUser;

    for (auto& a : args) { Q->emit("param", a.place); typed(a.type); }

    Type* ret = fi ? fi->ret : basic(Type::INT);
    if (e->kind == "builtin") {
        static const std::map<string, Type*> r = {
            {"malloc", pointerTo(basic(Type::VOID))}, {"calloc", pointerTo(basic(Type::VOID))},
            {"realloc", pointerTo(basic(Type::VOID))}, {"free", basic(Type::VOID)}};
        auto it = r.find(target);
        ret = it != r.end() ? it->second : basic(Type::INT);
    }
    string n = std::to_string(args.size());
    Val res; res.type = ret;
    if (ret->kind == Type::VOID) { Q->emit("call", target, n); res.place = ""; return res; }
    res.place = newTemp(ret);
    Q->emit("call", target, n, res.place);
    return res;
}

// ---- boolean expressions as jumps

BoolCode genCond(Node* e) {
    BoolCode b;
    const string& k = e->kind;
    if (k == "and") {
        BoolCode b1 = genCond(e->kids[0]);
        Q->backpatch(b1.truelist, Q->nextInstr());
        BoolCode b2 = genCond(e->kids[1]);
        b.truelist = b2.truelist;
        b.falselist = QuadList::merge(b1.falselist, b2.falselist);
        return b;
    }
    if (k == "or") {
        BoolCode b1 = genCond(e->kids[0]);
        Q->backpatch(b1.falselist, Q->nextInstr());
        BoolCode b2 = genCond(e->kids[1]);
        b.truelist = QuadList::merge(b1.truelist, b2.truelist);
        b.falselist = b2.falselist;
        return b;
    }
    if (k == "not") {
        BoolCode b1 = genCond(e->kids[0]);
        b.truelist = b1.falselist;
        b.falselist = b1.truelist;
        return b;
    }
    if (k == "rel") {
        Val a = genExpr(e->kids[0]);
        Val c = genExpr(e->kids[1]);
        Type* t = a.type->kind == Type::PTR || a.type->kind == Type::ARRAY ? a.type : c.type;
        if (a.type->isArith() && c.type->isArith()) {
            t = commonType(a.type, c.type);
            a = convert(a, t); c = convert(c, t);
            if (a.isConst && c.isConst && t->isInteger()) {   // -1 < 1u : known now (false)
                bool ok = true;
                long long r = eval(e->val, a.value, c.value, t, ok);
                int j = Q->emitJump("goto");
                if (r) b.truelist = QuadList::makeList(j); else b.falselist = QuadList::makeList(j);
                return b;
            }
        }
        b.truelist = QuadList::makeList(Q->emitJump("if", a.place, c.place, e->val));
        typed(t);
        b.falselist = QuadList::makeList(Q->emitJump("goto"));
        return b;
    }
    if (k == "num") {                                     // while (1), if (0)
        int j = Q->emitJump("goto");
        if (parseInt(e->val)) b.truelist = QuadList::makeList(j); else b.falselist = QuadList::makeList(j);
        return b;
    }
    Val v = genExpr(e);                                   // any other value: true when non-zero
    if (v.isConst) {                                      // if ('a'), while (RED + 1)
        int j = Q->emitJump("goto");
        if (v.value) b.truelist = QuadList::makeList(j); else b.falselist = QuadList::makeList(j);
        return b;
    }
    b.truelist = QuadList::makeList(Q->emitJump("if", v.place, "0", "!="));
    typed(v.type);
    b.falselist = QuadList::makeList(Q->emitJump("goto"));
    return b;
}

} // namespace icg
