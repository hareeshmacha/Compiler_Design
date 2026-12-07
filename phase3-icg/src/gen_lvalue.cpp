// Conversions, arithmetic (including pointer arithmetic) and l-values:
// variables, array elements, struct fields and pointer targets.
#include "gen.hpp"

namespace icg {

// emits  t = a op b  (folding when both are integer constants used as offsets)
string addOffsets(const string& a, const string& b, Type* resultType) {
    if (isNumber(a) && isNumber(b)) return std::to_string(std::stoll(a) + std::stoll(b));
    if (a == "0") return b;
    if (b == "0") return a;
    string t = newTemp(resultType ? resultType : basic(Type::INT));
    Q->emit("+", a, b, t);
    return t;
}

string scale(const Val& i, int w) {          // i * w, as a constant when possible
    if (i.isConst) return std::to_string(i.value * w);
    if (w == 1) return i.place;
    string t = newTemp(basic(Type::INT));
    Q->emit("*", i.place, std::to_string(w), t);
    return t;
}

// Converts a value to type `to` (more than 30 lines): constants are folded
// (with wrap-around), otherwise a cast instruction is emitted when the
// representation changes (int <-> float, widths, signedness, bool).
Val convert(const Val& v, Type* to, bool isExplicit) {
    Type* from = v.type;
    if (!to || !from || to->kind == Type::VOID) return v;
    if (to->kind == Type::REF) to = to->base;
    if (v.isConst && to->isInteger() && from->isInteger()) {   // (char) 321 -> 65, (unsigned) -1 -> 4294967295
        Val r = v; r.type = to;
        long long w = v.value;
        if (to->kind == Type::BOOL) w = w != 0;
        else if (to->kind == Type::CHAR) w = to->isUnsigned ? (w & 0xff) : (long long)(signed char)(w & 0xff);
        else if (to->kind == Type::SHORT) w = to->isUnsigned ? (w & 0xffff) : (long long)(short)(w & 0xffff);
        else if (to->kind == Type::INT || to->kind == Type::LONG) w = to->isUnsigned ? (w & 0xffffffffLL) : (long long)(int)(w & 0xffffffffLL);
        if (w != v.value) { r.value = w; r.place = std::to_string(w); }
        if (to->kind == Type::LLONG && to->isUnsigned && w < 0) r.place = std::to_string((unsigned long long)w);
        return r;
    }
    bool needCast = false;
    if (to->isArith() && from->isArith()) {
        if (to->isFloat() != from->isFloat() || (to->isFloat() && to->kind != from->kind)) needCast = true;
        else if (isExplicit && to->kind != from->kind) needCast = true;
        else if (to->kind == Type::BOOL && from->kind != Type::BOOL) needCast = !v.isConst;   // bool b = 5;  -> 1
        else if (to->kind == Type::CHAR && from->kind != Type::CHAR && from->kind != Type::BOOL) needCast = !v.isConst;
        else if (to->kind != from->kind && (to->kind == Type::SHORT || to->kind == Type::LLONG || from->kind == Type::LLONG)) needCast = !v.isConst;
        else if (to->isUnsigned != from->isUnsigned && to->kind != Type::BOOL && from->kind != Type::BOOL
                 && !(sizeOf(from) < sizeOf(to) && !to->isUnsigned))      // unsigned char -> int keeps its value
            needCast = !v.isConst;
    } else if (to->kind == Type::BOOL && from->kind == Type::PTR) {
        needCast = true;                                       // bool ok = ptr;  -> 0 or 1
    } else if (isExplicit && to->str() != from->str()) {
        needCast = true;
    }
    if (!needCast) { Val r = v; r.type = to; return r; }
    if (v.isConst && to->isFloat()) { Val r = v; r.place = v.place + ".0"; r.type = to; r.isConst = false; return r; }
    Val r; r.type = to; r.place = newTemp(to);
    Q->emit("cast", v.place, to->str(), r.place);
    typed(from);                                      // the type converted from
    return r;
}

Type* commonType(Type* a, Type* b) {
    if (a->kind == Type::DOUBLE || b->kind == Type::DOUBLE) return basic(Type::DOUBLE);
    if (a->kind == Type::FLOAT || b->kind == Type::FLOAT) return basic(Type::FLOAT);
    if (a->kind == Type::LLONG || b->kind == Type::LLONG) return (a->kind == Type::LLONG && a->isUnsigned) ? a : (b->kind == Type::LLONG ? b : a);
    if (a->kind == Type::LONG || b->kind == Type::LONG) return basic(Type::LONG);
    if ((a->kind == Type::INT && a->isUnsigned) || (b->kind == Type::INT && b->isUnsigned)) return a->isUnsigned ? a : b;
    return basic(Type::INT);
}


// a op b for arithmetic, bitwise and pointer arithmetic
Val arith(const string& op, Val a, Val b, Node* where) {
    bool aPtr = a.type->kind == Type::PTR, bPtr = b.type->kind == Type::PTR;
    if ((op == "+" || op == "-") && (aPtr || bPtr)) {
        if (aPtr && bPtr && op == "-") {                       // pointer difference, in elements
            string d = newTemp(basic(Type::INT));
            Q->emit("-", a.place, b.place, d);
            int w = sizeOf(a.type->base);
            if (w == 1) { Val r; r.place = d; r.type = basic(Type::INT); return r; }
            string q = newTemp(basic(Type::INT));
            Q->emit("/", d, std::to_string(w), q);
            Val r; r.place = q; r.type = basic(Type::INT); return r;
        }
        if (bPtr) std::swap(a, b);                             // int + ptr
        string off = scale(b, sizeOf(a.type->base));
        Val r; r.type = a.type; r.place = newTemp(a.type);
        Q->emit(op, a.place, off, r.place);
        return r;
    }
    if (!a.type->isArith() || !b.type->isArith()) {
        error(where, "invalid operands to '" + op + "' (" + a.type->str() + " and " + b.type->str() + ")");
        return a;
    }
    Type* t = commonType(a.type, b.type);
    if ((op == "%" || op == "<<" || op == ">>" || op == "&" || op == "|" || op == "^") && t->isFloat())
        error(where, "operator '" + op + "' needs integer operands");
    a = convert(a, t); b = convert(b, t);
    if (a.isConst && b.isConst && t->isInteger()) {          // 20 / 4  ->  5
        bool ok = true;
        long long v = eval(op, a.value, b.value, t, ok);
        if (ok) return convert(constant(v, basic(Type::LLONG)), t);
    }
    Val r; r.type = t; r.place = newTemp(t);
    Q->emit(op, a.place, b.place, r.place);
    return r;
}

// ---- l-values

LValue makeVar(const string& name, Type* t) { return {LValue::VAR, name, "", t}; }

LValue withOffset(const LValue& lv, const string& off, Type* t) {
    switch (lv.kind) {
        case LValue::VAR:     return {LValue::INDEXED, lv.base, off, t};
        case LValue::INDEXED: return {LValue::INDEXED, lv.base, addOffsets(lv.offset, off), t};
        case LValue::DEREF:   return {LValue::DEREF, addOffsets(lv.base, off, pointerTo(t)), "", t};
    }
    return lv;
}

Val loadValue(const LValue& lv) {
    Val r; r.type = lv.type;
    if (lv.type->kind == Type::ARRAY) {                         // array decays to a pointer
        r.type = pointerTo(lv.type->base);
        if (lv.kind == LValue::DEREF) { r.place = lv.base; return r; }
        string a = newTemp(r.type);
        Q->emit("addr", lv.base, "", a);
        if (lv.kind == LValue::INDEXED && lv.offset != "0") {
            string b = newTemp(r.type);
            Q->emit("+", a, lv.offset, b);
            a = b;
        }
        r.place = a;
        return r;
    }
    if (lv.kind == LValue::VAR) { r.place = lv.base; return r; }
    r.place = newTemp(lv.type);
    if (lv.kind == LValue::INDEXED) Q->emit("iload", lv.base, lv.offset, r.place);
    else Q->emit("load", lv.base, "", r.place);
    return r;
}

void storeValue(const LValue& lv, const Val& v) {
    if (lv.kind == LValue::VAR) Q->emit("=", v.place, "", lv.base);
    else if (lv.kind == LValue::INDEXED) Q->emit("istore", v.place, lv.offset, lv.base);
    else Q->emit("store", v.place, "", lv.base);
    typed(lv.type);                                   // width of the store (char, double, struct ...)
}

Val addressOf(const LValue& lv) {
    Val r; r.type = pointerTo(lv.type);
    if (lv.kind == LValue::DEREF) { r.place = lv.base; return r; }
    string a = newTemp(r.type);
    Q->emit("addr", lv.base, "", a);
    if (lv.kind == LValue::INDEXED && lv.offset != "0") {
        string b = newTemp(r.type);
        Q->emit("+", a, lv.offset, b);
        a = b;
    }
    r.place = a;
    return r;
}

const Record* recordOf(Type* t) {
    if (!t || t->kind != Type::RECORD) return nullptr;
    auto it = g_records.find(t->tag);
    return it == g_records.end() ? nullptr : &it->second;
}

// does a call return a reference (so it can be assigned to)? found by a dry run
static bool callReturnsRef(Node* e) {
    size_t n = Q->code.size(), ns = F->syms.size(), ne = errors.size();
    int tc = tempCount, fo = frameOffset;
    Val v = genCall(e);
    Q->code.resize(n); F->syms.resize(ns); errors.resize(ne);
    tempCount = tc; frameOffset = fo;
    return v.type && v.type->kind == Type::REF;
}

bool isLValueNode(Node* e) {
    if (e->kind == "id") return !enumConsts.count(e->val) && !(funcs.count(e->val) && !lookup(e->val));
    if (e->kind == "call") return Q && callReturnsRef(e);
    if (e->kind == "ternary") return isLValueNode(e->kids[1]) && isLValueNode(e->kids[2]);
    return e->kind == "index" || e->kind == "dot" || e->kind == "arrow" || e->kind == "deref";
}

LValue fieldOf(const LValue& obj, const string& field, Node* where, bool viaPointer, const string& ptrPlace) {
    const Record* r = recordOf(obj.type);
    if (!r) { error(where, "member '" + field + "' requested from a non-struct value"); return makeVar(field, basic(Type::INT)); }
    int fieldOffset = 0;
    const Field* f = findMember(*r, field, fieldOffset);
    if (!f) { error(where, r->kind + " " + r->name + " has no member named '" + field + "'"); return makeVar(field, basic(Type::INT)); }
    if (f->access != "public" && curClass != r->name)
        error(where, "'" + field + "' is " + f->access + " in " + r->kind + " " + r->name);
    string off = std::to_string(fieldOffset);
    if (viaPointer) return {LValue::DEREF, addOffsets(ptrPlace, off, pointerTo(f->type)), "", f->type};
    return withOffset(obj, off, f->type);
}

// Translates an expression that names memory (more than 30 lines):
// variables, references, a[i] (arrays and pointers, also i[a]), s.f, p->f,
// *p, calls returning references and (c ? a : b).
LValue genLValue(Node* e) {
    const string& k = e->kind;
    if (k == "id") {
        const Sym* s = lookup(e->val);
        if (s) {
            if (s->type->kind == Type::REF) return {LValue::DEREF, s->ir, "", s->type->base};   // references dereference themselves
            return makeVar(s->ir, s->type);
        }
        if (!curClass.empty()) {                                // field used inside a method: this->field
            const Record& r = g_records[curClass];
            int unused = 0;
            if (findMember(r, e->val, unused)) return fieldOf({LValue::DEREF, "this", "", recordType(curClass)}, e->val, e, true, "this");
        }
        error(e, "'" + e->val + "' was not declared");
        return makeVar(e->val, basic(Type::INT));
    }
    if (k == "index") {
        Node* a = e->kids[0];
        Node* ix = e->kids[1];
        // 1[a] means a[1]: if the left side is the integer, swap the operands
        if (peekType(a)->isInteger()) {
            Type* other = peekType(ix);
            if (other->kind == Type::ARRAY || other->kind == Type::PTR) std::swap(a, ix);
        }
        Val idx = convert(genExpr(ix), basic(Type::INT));
        if (isLValueNode(a)) {
            LValue base = genLValue(a);
            if (base.type->kind == Type::ARRAY) {
                Type* elem = base.type->base;
                return withOffset(base, scale(idx, sizeOf(elem)), elem);
            }
            Val p = loadValue(base);
            if (p.type->kind != Type::PTR) { error(e, "subscripted value is not an array or pointer"); return base; }
            return {LValue::DEREF, addOffsets(p.place, scale(idx, sizeOf(p.type->base)), p.type), "", p.type->base};
        }
        Val p = genExpr(a);
        if (p.type->kind != Type::PTR) { error(e, "subscripted value is not an array or pointer"); return makeVar(p.place, p.type); }
        return {LValue::DEREF, addOffsets(p.place, scale(idx, sizeOf(p.type->base)), p.type), "", p.type->base};
    }
    if (k == "dot") {
        if (!isLValueNode(e->kids[0])) {
            Val v = genExpr(e->kids[0]);
            return fieldOf(makeVar(v.place, v.type), e->val, e, false, "");
        }
        return fieldOf(genLValue(e->kids[0]), e->val, e, false, "");
    }
    if (k == "arrow") {
        Val p = genExpr(e->kids[0]);
        if (p.type->kind != Type::PTR) { error(e, "'->' used on a non-pointer"); return makeVar(p.place, p.type); }
        return fieldOf({LValue::DEREF, p.place, "", p.type->base}, e->val, e, true, p.place);
    }
    if (k == "deref") {
        Val p = genExpr(e->kids[0]);
        if (p.type->kind != Type::PTR) { error(e, "'*' applied to a non-pointer"); return makeVar(p.place, p.type); }
        return {LValue::DEREF, p.place, "", p.type->base};
    }
    if (k == "call") {                                          // f(x) = 5 when f returns a reference
        Val v = genCall(e);
        if (v.type && v.type->kind == Type::REF) return {LValue::DEREF, v.place, "", v.type->base};
        error(e, "expression is not assignable");
        return makeVar(v.place, v.type ? v.type : basic(Type::INT));
    }
    if (k == "ternary" && isLValueNode(e)) {                    // (c ? a : b) = 5
        Val addr = addressOfExpr(e, false);
        return {LValue::DEREF, addr.place, "", addr.type->base};
    }
    error(e, "expression is not assignable");
    Val v = genExpr(e);
    return makeVar(v.place, v.type);
}

} // namespace icg
