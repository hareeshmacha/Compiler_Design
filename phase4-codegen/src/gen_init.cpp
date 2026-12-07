// Initializers of arrays, structs and unions, following the C rules:
//   positional      int a[4] = {1, 2};            the rest is set to 0
//   designated      int a[6] = {[4] = 9, [1] = 7};   struct P p = {.y = 2, .x = 1};
//   nested          .in.x = 3, [1].y = 4
//   brace elision   struct { int a[2]; int b; } s = {1, 2, 3};   inner braces may be left out
//   strings         char s[] = "abc";   char names[2][4] = {"ab", "cd"};
//
// The initializer is first resolved into "slots": byte offset -> (type, value).
// Locals then get one store per slot (missing scalars stored as 0); globals and
// statics get a constant text such as {1, 0, 9}.
#include "gen.hpp"
#include <set>
#include <functional>
#include <algorithm>

namespace icg {

namespace {

struct Slot {
    Type* type;
    Node* expr;          // value to evaluate, or
    string text;         // literal text (a character of a string, or "0")
};
using Slots = std::map<int, Slot>;

bool isAggregate(Type* t) { return t->kind == Type::ARRAY || t->kind == Type::RECORD; }
bool isCharArray(Type* t) { return t->kind == Type::ARRAY && t->base->kind == Type::CHAR; }
bool globalContext() { return Q == nullptr; }

// number of members a list can fill; -1 = no limit (array of unknown size)
int memberCount(Type* t) {
    if (t->kind == Type::ARRAY) return t->length > 0 ? t->length : -1;
    const Record* r = recordOf(t);
    if (!r) return 0;
    return r->kind == "union" ? 1 : (int)r->fields.size();
}

Type* memberAt(Type* t, int pos, int& off) {
    if (t->kind == Type::ARRAY) { off = pos * sizeOf(t->base); return t->base; }
    const Record* r = recordOf(t);
    off = r->fields[pos].offset;
    return r->fields[pos].type;
}

// an expression whose value is a whole struct (struct copy), so no brace elision
bool isStructValue(Node* e) {
    static const std::set<string> literal = {"num", "fnum", "chr", "str", "ilist", "neg", "desig"};
    if (literal.count(e->kind) || globalContext()) return false;
    return peekType(e)->kind == Type::RECORD;
}

bool needsElision(Type* mt, Node* item) {
    return isAggregate(mt) && item->kind != "ilist" && !(isCharArray(mt) && item->kind == "str") && !isStructValue(item);
}

void initObject(Type* t, Node* init, int off, Slots& s);
void initList(Type* t, const vector<Node*>& items, int off, Slots& s);

// fill the members of t from items[i...] without braces
void elide(Type* t, const vector<Node*>& items, size_t& i, int off, Slots& s) {
    int n = memberCount(t);
    for (int pos = 0; (n < 0 || pos < n) && i < items.size() && items[i]->kind != "desig"; ++pos) {
        int mo;
        Type* mt = memberAt(t, pos, mo);
        if (needsElision(mt, items[i])) elide(mt, items, i, off + mo, s);
        else { initObject(mt, items[i], off + mo, s); ++i; }
    }
}

bool resolveDesignator(Type* t, Node* d, int& pos, Type*& mt, int& moff) {
    if (d->kind == "didx") {
        if (t->kind != Type::ARRAY) { error(d, "array index in initializer of a non-array"); return false; }
        bool ok = true;
        long long idx = evalConst(d->kids[0], ok);
        if (!ok || idx < 0 || (t->length > 0 && idx >= t->length)) { error(d, "array index in initializer out of range"); return false; }
        pos = (int)idx; mt = t->base; moff = pos * sizeOf(t->base);
        return true;
    }
    const Record* r = recordOf(t);
    if (!r) { error(d, "field name '" + d->val + "' in initializer of a non-struct"); return false; }
    for (size_t k = 0; k < r->fields.size(); ++k)
        if (r->fields[k].name == d->val) { pos = (int)k; mt = r->fields[k].type; moff = r->fields[k].offset; return true; }
    error(d, r->kind + " " + r->name + " has no member named '" + d->val + "'");
    return false;
}

// Fills the slots of an aggregate from a { ... } list (more than 30 lines):
// positional items, designators (.x = / [i] =) that move the position, and
// brace elision for members that are themselves arrays or structs.
void initList(Type* t, const vector<Node*>& items, int off, Slots& s) {
    size_t i = 0;
    int pos = 0, n = memberCount(t);
    while (i < items.size()) {
        Node* it = items[i];
        if (it->kind == "desig") {                       // .a.b = v   or   [2] = v
            Type* ct = t;
            int coff = off, first = 0;
            bool ok = true;
            for (size_t k = 0; k + 1 < it->kids.size() && ok; ++k) {
                int p, mo;
                Type* mt;
                ok = resolveDesignator(ct, it->kids[k], p, mt, mo);
                if (!ok) break;
                if (k == 0) first = p;
                ct = mt;
                coff += mo;
            }
            if (ok) initObject(ct, it->kids.back(), coff, s);
            pos = first + 1;
            ++i;
            continue;
        }
        if (n >= 0 && pos >= n) { error(it, "excess elements in initializer"); return; }
        int mo;
        Type* mt = memberAt(t, pos, mo);
        if (needsElision(mt, it)) elide(mt, items, i, off + mo, s);
        else { initObject(mt, it, off + mo, s); ++i; }
        ++pos;
    }
}

void initObject(Type* t, Node* init, int off, Slots& s) {
    Node* str = init->kind == "str" ? init
              : (init->kind == "ilist" && init->kids.size() == 1 && init->kids[0]->kind == "str") ? init->kids[0] : nullptr;
    if (isCharArray(t) && str) {                         // char s[4] = "abc"
        vector<string> cs = stringChars(str->val);
        if (t->length > 0 && (int)cs.size() > t->length) error(init, "initializer string is too long for its array");
        cs.push_back("'\\0'");
        for (int k = 0; k < t->length; ++k) s[off + k] = {t->base, nullptr, k < (int)cs.size() ? cs[k] : "0"};
        return;
    }
    if (isAggregate(t)) {
        if (init->kind == "ilist") { initList(t, init->kids, off, s); return; }
        if (t->kind == Type::RECORD) { s[off] = {t, init, ""}; return; }   // struct copied from another struct
        error(init, "an array needs a { } initializer");
        return;
    }
    if (init->kind == "ilist") {                         // int x = {5};
        if (init->kids.empty()) s[off] = {t, nullptr, "0"};
        else initObject(t, init->kids[0], off, s);
        return;
    }
    s[off] = {t, init, ""};
}

// every scalar position of an object (for zero-filling what was not initialized)
void forEachScalar(Type* t, int off, const std::function<void(Type*, int)>& f) {
    if (t->kind == Type::ARRAY) {
        for (int k = 0; k < t->length; ++k) forEachScalar(t->base, off + k * sizeOf(t->base), f);
        return;
    }
    if (const Record* r = recordOf(t)) {
        if (r->kind == "union") { if (!r->fields.empty()) forEachScalar(r->fields[0].type, off, f); return; }
        for (auto& fl : r->fields) forEachScalar(fl.type, off + fl.offset, f);
        return;
    }
    f(t, off);
}

Slots resolve(Type* t, Node* init) {
    Slots s;
    initObject(t, init, 0, s);
    // zero every scalar no slot covers
    std::vector<std::pair<int, int>> covered;
    for (auto& [o, sl] : s) covered.push_back({o, o + sizeOf(sl.type)});
    Slots zeros;
    forEachScalar(t, 0, [&](Type* st, int o) {
        for (auto& c : covered) if (o >= c.first && o < c.second) return;
        zeros[o] = {st, nullptr, "0"};
    });
    for (auto& z : zeros) s.insert(z);
    return s;
}

// constant text of one scalar initializer (globals and statics)
string floatText(string v) {                         // 1.5f -> 1.5
    while (!v.empty() && (v.back() == 'f' || v.back() == 'F' || v.back() == 'l' || v.back() == 'L')) v.pop_back();
    return v;
}

// address of a part of a global or static known at compile time:
// arr, arr[2][1], pt.y, list[3].name  ->  base variable + byte offset
static bool constAddress(Node* e, string& base, long long& off, Type*& t) {
    if (e->kind == "id") {
        const Sym* s = lookup(e->val);
        if (!s || (s->kind != "global" && s->kind != "static")) return false;
        base = s->ir; off = 0; t = s->type;
        return true;
    }
    if (e->kind == "index") {
        bool ok = true;
        if (!constAddress(e->kids[0], base, off, t) || t->kind != Type::ARRAY) return false;
        long long i = evalConst(e->kids[1], ok);
        if (!ok) return false;
        t = t->base; off += i * sizeOf(t);
        return true;
    }
    if (e->kind == "dot") {
        if (!constAddress(e->kids[0], base, off, t)) return false;
        const Record* r = recordOf(t);
        int fo = 0;
        const Field* f = r ? findMember(*r, e->val, fo) : nullptr;
        if (!f) return false;
        off += fo; t = f->type;
        return true;
    }
    return false;
}

static string addressText(const string& base, long long off) {
    return "&" + base + (off ? "+" + std::to_string(off) : "");
}

string scalarText(Node* init, Node* where) {
    if (init->kind == "str" || init->kind == "chr") return init->val;
    if (init->kind == "fnum") return floatText(init->val);
    if (init->kind == "neg" && init->kids[0]->kind == "fnum") return "-" + floatText(init->kids[0]->val);
    if (init->kind == "id" && init->val == "NULL" && !lookup("NULL")) return "0";
    // address constants: &global, a global array (decays), a function name
    Node* target = init->kind == "addr" ? init->kids[0] : init;
    if (target->kind == "id") {
        const Sym* s = lookup(target->val);
        if (s && (s->kind == "global" || s->kind == "static") && (init->kind == "addr" || s->type->kind == Type::ARRAY))
            return "&" + s->ir;
        if (!s && funcs.count(target->val)) return funcs[target->val].ir;
    }
    {   // &arr[1][0], &pt.y, arr[1] (a row decays), arr + 2, &x + 1
        string base; long long off = 0; Type* t = nullptr;
        if (init->kind == "addr" && constAddress(init->kids[0], base, off, t)) return addressText(base, off);
        if ((init->kind == "index" || init->kind == "dot") && constAddress(init, base, off, t) && t->kind == Type::ARRAY)
            return addressText(base, off);
        if (init->kind == "bin" && (init->val == "+" || init->val == "-")) {
            Node* a = init->kids[0];
            bool ok = true;
            long long k = evalConst(init->kids[1], ok);
            int elem = 0;
            if (ok && a->kind == "addr" && constAddress(a->kids[0], base, off, t)) elem = sizeOf(t);
            else if (ok && constAddress(a, base, off, t) && t->kind == Type::ARRAY) elem = sizeOf(t->base);
            if (elem) return addressText(base, off + (init->val == "+" ? k : -k) * elem);
        }
    }
    bool ok = true;
    long long v = evalConst(init, ok);
    if (!ok) { error(where, "initializer of a global or static variable must be constant"); return "?"; }
    return std::to_string(v);
}

// nested text {..} of an object from its slots
string slotsText(Type* t, int off, Slots& s, Node* where) {
    auto it = s.find(off);
    if (it != s.end() && (it->second.type == t || !isAggregate(t)))
        return it->second.expr ? scalarText(it->second.expr, where) : it->second.text;
    if (t->kind == Type::ARRAY) {
        string out = "{";
        for (int k = 0; k < t->length; ++k) out += (k ? ", " : "") + slotsText(t->base, off + k * sizeOf(t->base), s, where);
        return out + "}";
    }
    if (const Record* r = recordOf(t)) {
        string out = "{";
        if (r->kind == "union") {                        // the member that was initialized
            auto at = s.find(off);
            for (auto& fl : r->fields)                   // a scalar member: the one of the stored type
                if (at != s.end() && !isAggregate(fl.type) && at->second.type->str() == fl.type->str())
                    return out + "." + fl.name + " = " + slotsText(fl.type, off + fl.offset, s, where) + "}";
            for (auto& fl : r->fields) {
                auto f = s.find(off + fl.offset);
                if (f != s.end() && (f->second.expr || f->second.text != "0" || &fl == &r->fields.back()))
                    return out + "." + fl.name + " = " + slotsText(fl.type, off + fl.offset, s, where) + "}";
            }
            return out + "0}";
        }
        for (size_t k = 0; k < r->fields.size(); ++k)
            out += (k ? ", " : "") + slotsText(r->fields[k].type, off + r->fields[k].offset, s, where);
        return out + "}";
    }
    return "0";
}

} // namespace

// int a[] = {1, 2, 3}  /  {[9] = 1}  /  "abc" : the length comes from the initializer
Type* completeArray(Type* t, Node* init) {
    if (t->kind != Type::ARRAY || t->length != 0 || !init) return t;
    int n = 0;
    Node* str = init->kind == "str" ? init
              : (init->kind == "ilist" && init->kids.size() == 1 && init->kids[0]->kind == "str") ? init->kids[0] : nullptr;
    if (str && t->base->kind == Type::CHAR) n = (int)stringChars(str->val).size() + 1;
    else if (init->kind == "ilist") {
        Type* probe = arrayOf(t->base, 1 << 20);         // large enough; count the highest element used
        Slots s;
        initObject(probe, init, 0, s);
        int es = sizeOf(t->base);
        int last = -1;
        for (auto& [o, sl] : s) last = std::max(last, o / es);
        n = last + 1;
    }
    return arrayOf(t->base, n);
}

bool usesInitializerRules(Type* t, Node* init) {
    return isAggregate(t) && (init->kind == "ilist" || (isCharArray(t) && init->kind == "str"));
}

void initialize(const LValue& target, Type* t, Node* init) {
    if (!usesInitializerRules(t, init)) {                // int x = 5;  struct P q = p;
        if (init->kind == "ilist") { if (!init->kids.empty()) initialize(target, t, init->kids[0]); return; }
        assignTo(target, genExpr(init), init);
        return;
    }
    Slots s = resolve(t, init);
    for (auto& [o, sl] : s) {
        LValue el = withOffset(target, std::to_string(o), sl.type);
        if (sl.expr) assignTo(el, genExpr(sl.expr), sl.expr);
        else { Val c; c.place = sl.text; c.type = sl.type; storeValue(el, c); }
    }
}

// the initial value of a global or static, scalar by scalar, for the data section
vector<DataItem> initData(Node* init, Type* t, Node* where) {
    size_t ne = errors.size();                        // initText already reported any error
    vector<DataItem> items;
    if (!usesInitializerRules(t, init)) {
        if (init->kind == "ilist") return init->kids.empty() ? items : initData(init->kids[0], t, where);
        items.push_back({0, t, scalarText(init, where)});
    } else {
        Slots s = resolve(t, init);
        for (auto& [o, sl] : s) items.push_back({o, sl.type, sl.expr ? scalarText(sl.expr, where) : sl.text});
    }
    errors.resize(ne);
    return items;
}

string initText(Node* init, Type* t, Node* where) {
    if (!usesInitializerRules(t, init)) {
        if (init->kind == "ilist") return init->kids.empty() ? "0" : initText(init->kids[0], t, where);
        return scalarText(init, where);
    }
    if (isCharArray(t) && init->kind == "str") return init->val;    // char msg[] = "hey"
    Slots s = resolve(t, init);
    return slotsText(t, 0, s, where);
}

} // namespace icg
