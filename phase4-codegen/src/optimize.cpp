// Machine-independent optimisation of the three-address code.
// See include/optimize.hpp for the list of optimisations.
//
// Safety rule: values are only propagated for "tracked" names: temporaries,
// locals and parameters of scalar type whose address is never taken (no
// "x = &y" on them). Such a name can only change through an instruction that
// names it, never through a pointer or inside a called function, so what is
// known about it holds until it is assigned again. Globals, arrays, structs
// and anything whose address escapes are left alone.
#include "optimize.hpp"
#include "gen.hpp"
#include <set>
#include <vector>
#include <functional>

namespace opt {

Stats stats;

using std::string;
using std::vector;

namespace {

icg::FuncOut* F = nullptr;
std::map<string, const icg::Sym*> syms;
std::set<string> tracked;

void count(const string& what, int n = 1) { stats.applied[what] += n; }

Type* typeOf(const string& name) {
    auto it = syms.find(name);
    return it == syms.end() ? nullptr : it->second->type;
}

bool isIntLit(const string& s) {
    if (s.empty()) return false;
    if (s[0] == '\'') return true;
    return icg::isNumber(s);
}

long long litValue(const string& s) {
    if (s[0] == '\'') {
        long long v = icg::charValue(s);
        if (icg::stringChars(s).size() == 1) v = (signed char)v;
        return v;
    }
    if (s[0] == '-') return std::stoll(s);
    return (long long)std::stoull(s);
}

// value v as a literal of type t (wrapped to its width)
string litText(long long v, Type* t) {
    int size = sizeOf(t);
    if (t->kind == Type::BOOL) return v ? "1" : "0";
    if (size == 1) v = t->isUnsigned ? (long long)(unsigned char)v : (long long)(signed char)v;
    else if (size == 2) v = t->isUnsigned ? (long long)(unsigned short)v : (long long)(short)v;
    else if (size == 4) v = t->isUnsigned ? (long long)(unsigned int)v : (long long)(int)v;
    return std::to_string(v);
}

bool integerLike(Type* t) { return t && (t->isInteger() || t->kind == Type::PTR); }
bool isTarget(int instr, const vector<Quad>& c) {
    for (auto& q : c) if ((q.op == "goto" || q.op == "if") && q.target == instr) return true;
    return false;
}

bool isBinary(const string& op) {
    static const std::set<string> ops = {"+", "-", "*", "/", "%", "&", "|", "^", "<<", ">>"};
    return ops.count(op) > 0;
}

// name defined by q ("" if none)
string defOf(const Quad& q) {
    const string& op = q.op;
    if (op == "=" || op == "uminus" || op == "~" || op == "cast" || op == "addr" || op == "load" ||
        op == "iload" || op == "call" || op == "vaarg" || isBinary(op)) return q.result;
    return "";
}

// visits every operand of q that is read, with a flag saying whether a
// literal may be put there
void forUses(Quad& q, const std::function<void(string&, bool)>& f) {
    const string& op = q.op;
    if (op == "=" || op == "uminus" || op == "~" || op == "cast" || op == "param" || op == "return") f(q.arg1, true);
    else if (isBinary(op) || op == "if") { f(q.arg1, true); f(q.arg2, true); }
    else if (op == "load") f(q.arg1, false);
    else if (op == "store") { f(q.arg1, true); f(q.result, false); }
    else if (op == "iload") f(q.arg2, true);
    else if (op == "istore") { f(q.arg1, true); f(q.arg2, true); }
}

// every name that appears anywhere in q (for counting uses)
void forNames(const Quad& q, const std::function<void(const string&)>& f) {
    Quad c = q;
    forUses(c, [&](string& x, bool) { f(x); });
    if (q.op == "addr" || q.op == "iload" || q.op == "vaarg" || q.op == "vastart" || q.op == "vaend") f(q.arg1);
    if (q.op == "istore") f(q.result);
    if (q.op == "vaarg") f(q.arg1);
}

std::map<string, int> useCounts(const vector<Quad>& c) {
    std::map<string, int> n;
    for (auto& q : c) if (q.op != "nop") forNames(q, [&](const string& x) { n[x]++; });
    return n;
}

void findTracked() {
    tracked.clear();
    std::set<string> escaped;
    for (auto& q : F->code.code) {
        if (q.op == "addr") escaped.insert(q.arg1);
        if (q.op == "vastart") escaped.insert(q.arg1);
    }
    for (auto& s : F->syms) {
        Type* t = s.type;
        bool scalar = t->isArith() || t->kind == Type::PTR || t->kind == Type::REF;
        if (scalar && !escaped.count(s.ir)) tracked.insert(s.ir);
    }
}

// ---- 1-3: folding, algebraic simplification, strength reduction
bool simplify(vector<Quad>& c) {
    bool changed = false;
    for (auto& q : c) {
        if ((q.op == "uminus" || q.op == "~" || q.op == "cast") && isIntLit(q.arg1)) {   // - 5, (char) 300
            Type* r = typeOf(q.result);
            Type* from = q.op == "cast" ? q.ty : r;
            if (!r || !r->isInteger() || !from || !from->isInteger()) continue;
            long long v = litValue(q.arg1);
            if (q.op == "cast") v = std::stoll(litText(v, from));
            v = q.op == "uminus" ? (long long)(0ULL - (unsigned long long)v) : q.op == "~" ? ~v : v;
            q.op = "="; q.ty = r; q.arg1 = litText(v, r); q.arg2 = "";
            count("constant folding");
            changed = true;
            continue;
        }
        if (!isBinary(q.op)) continue;
        Type* r = typeOf(q.result);
        if (!integerLike(r)) continue;
        bool la = isIntLit(q.arg1), lb = isIntLit(q.arg2);
        auto toCopy = [&](const string& x, const char* why) {
            q.op = "="; q.ty = typeOf(x) ? typeOf(x) : r; q.arg1 = x; q.arg2 = ""; count(why); changed = true;
        };
        auto toConst = [&](long long v, const char* why) {
            q.op = "="; q.ty = r; q.arg1 = litText(v, r); q.arg2 = ""; count(why); changed = true;
        };
        if (la && lb && r->isInteger()) {                         // 1. constant folding
            bool ok = true;
            long long v = icg::eval(q.op, litValue(q.arg1), litValue(q.arg2), r, ok);
            if (ok) toConst(v, "constant folding");
            continue;
        }
        // 2. algebraic identities (the other operand is a name: no side effects)
        long long a = la ? litValue(q.arg1) : 0, b = lb ? litValue(q.arg2) : 0;
        string op = q.op;
        Type* xt = typeOf(lb ? q.arg1 : q.arg2);
        bool sameClass = xt && (r->kind == Type::PTR ? xt->kind == Type::PTR
                                                     : (xt->isInteger() && (sizeOf(xt) == 8) == (sizeOf(r) == 8)));
        if (!sameClass) continue;
        if (lb && b == 0 && (op == "+" || op == "-" || op == "|" || op == "^" || op == "<<" || op == ">>")) { toCopy(q.arg1, "algebraic simplification"); continue; }
        if (la && a == 0 && (op == "+" || op == "|" || op == "^")) { toCopy(q.arg2, "algebraic simplification"); continue; }
        if (lb && b == 1 && (op == "*" || op == "/")) { toCopy(q.arg1, "algebraic simplification"); continue; }
        if (la && a == 1 && op == "*") { toCopy(q.arg2, "algebraic simplification"); continue; }
        if (r->kind == Type::PTR) continue;
        if ((lb && b == 0 && (op == "*" || op == "&")) || (la && a == 0 && (op == "*" || op == "&"))) { toConst(0, "algebraic simplification"); continue; }
        if (sizeOf(r) == 8) continue;                             // 3. strength reduction (32-bit values)
        auto log2of = [](long long v) { int k = 0; while (k < 31 && (1LL << k) != v) ++k; return (k < 31 && v > 1) ? k : -1; };
        if (op == "*" && lb && log2of(b) > 0) { q.op = "<<"; q.arg2 = std::to_string(log2of(b)); count("strength reduction"); changed = true; continue; }
        if (op == "*" && la && log2of(a) > 0) { q.op = "<<"; q.arg1 = q.arg2; q.arg2 = std::to_string(log2of(a)); count("strength reduction"); changed = true; continue; }
        if (r->isUnsigned && lb && log2of(b) > 0 && xt->isUnsigned) {
            if (op == "/") { q.op = ">>"; q.arg2 = std::to_string(log2of(b)); count("strength reduction"); changed = true; }
            else if (op == "%") { q.op = "&"; q.arg2 = std::to_string(b - 1); count("strength reduction"); changed = true; }
        }
    }
    return changed;
}

// ---- 4-5: constant and copy propagation inside basic blocks
bool propagate(vector<Quad>& c) {
    bool changed = false;
    std::set<int> leaders = {1};
    for (size_t i = 0; i < c.size(); ++i) {
        if (c[i].op == "goto" || c[i].op == "if") { leaders.insert(c[i].target); leaders.insert((int)i + 2); }
        if (c[i].op == "return") leaders.insert((int)i + 2);
    }
    std::map<string, string> known;                    // tracked name -> literal or tracked name
    for (size_t i = 0; i < c.size(); ++i) {
        if (leaders.count((int)i + 1)) known.clear();
        Quad& q = c[i];
        if (q.op == "nop") continue;
        forUses(q, [&](string& x, bool literalOk) {
            auto it = known.find(x);
            if (it == known.end()) return;
            if (isIntLit(it->second) && !literalOk) return;
            x = it->second;
            count(isIntLit(x) ? "constant propagation" : "copy propagation");
            changed = true;
        });
        string d = defOf(q);
        if (d.empty()) continue;
        known.erase(d);                                 // d changes: forget it and its copies
        for (auto it = known.begin(); it != known.end();) it = it->second == d ? known.erase(it) : std::next(it);
        if (q.op != "=" || !tracked.count(d)) continue;
        Type* t = typeOf(d);
        if (isIntLit(q.arg1) && t->isInteger()) known[d] = litText(litValue(q.arg1), t);
        else if (tracked.count(q.arg1) && q.arg1 != d && typeOf(q.arg1)->str() == t->str()) known[d] = q.arg1;
    }
    return changed;
}

// ---- 6: conditions on constants
bool constantConditions(vector<Quad>& c) {
    bool changed = false;
    for (auto& q : c) {
        if (q.op != "if" || !isIntLit(q.arg1) || !isIntLit(q.arg2.empty() ? "0" : q.arg2)) continue;
        Type* t = q.ty && q.ty->isInteger() ? q.ty : basic(Type::INT);
        bool ok = true;
        long long r = icg::eval(q.result.empty() ? "!=" : q.result, litValue(q.arg1),
                                litValue(q.arg2.empty() ? "0" : q.arg2), t, ok);
        if (!ok) continue;
        if (r) { q.op = "goto"; q.arg1 = q.arg2 = q.result = ""; }
        else q.op = "nop";
        count("constant condition");
        changed = true;
    }
    return changed;
}

// ---- 7: t = a op b; v = t   ->   v = a op b   (t used only there)
bool forwardCopies(vector<Quad>& c) {
    bool changed = false;
    auto uses = useCounts(c);
    for (size_t i = 0; i + 1 < c.size(); ++i) {
        Quad& a = c[i];
        Quad& b = c[i + 1];
        string t = defOf(a);
        if (t.empty() || b.op != "=" || b.arg1 != t || uses[t] != 1) continue;
        if (syms.count(t) == 0 || syms[t]->kind != "temp" || isTarget((int)i + 2, c)) continue;
        Type* vt = typeOf(b.result);
        if (!vt || !typeOf(t) || vt->str() != typeOf(t)->str()) continue;
        if (a.op == "=") a.ty = b.ty;
        a.result = b.result;
        b.op = "nop";
        count("copy forwarding");
        changed = true;
        uses = useCounts(c);
    }
    return changed;
}

// ---- 8: dead code
bool deadCode(vector<Quad>& c) {
    bool changed = false;
    // unreachable instructions
    vector<bool> seen(c.size() + 2, false);
    vector<int> work = {1};
    while (!work.empty()) {
        int n = work.back(); work.pop_back();
        if (n < 1 || n > (int)c.size() || seen[n]) continue;
        seen[n] = true;
        const Quad& q = c[n - 1];
        if (q.op == "goto") { work.push_back(q.target); continue; }
        if (q.op == "if") work.push_back(q.target);
        if (q.op != "return") work.push_back(n + 1);
    }
    for (size_t i = 0; i < c.size(); ++i)
        if (!seen[i + 1] && c[i].op != "nop") { c[i].op = "nop"; count("unreachable code removed"); changed = true; }
    // values that are never used
    auto uses = useCounts(c);
    for (auto& q : c) {
        string d = defOf(q);
        if (d.empty() || !tracked.count(d) || uses[d] > 0) continue;
        if (q.op == "call") { q.result = ""; count("dead assignment removed"); changed = true; }
        else if (q.op != "vaarg") { q.op = "nop"; count("dead assignment removed"); changed = true; }
    }
    return changed;
}

string inverse(const string& rel) {
    if (rel == "<") return ">=";
    if (rel == ">=") return "<";
    if (rel == ">") return "<=";
    if (rel == "<=") return ">";
    if (rel == "==") return "!=";
    return "==";
}

// next instruction that is not a nop, at or after n
int nextReal(const vector<Quad>& c, int n) {
    while (n <= (int)c.size() && c[n - 1].op == "nop") ++n;
    return n;
}

// ---- 9: jumps
bool jumps(vector<Quad>& c) {
    bool changed = false;
    for (size_t i = 0; i < c.size(); ++i) {               // jump to a jump: go straight to its target
        Quad& q = c[i];
        if (q.op != "goto" && q.op != "if") continue;
        for (int hops = 0; hops < 10; ++hops) {
            int t = nextReal(c, q.target);
            if (t > (int)c.size() || c[t - 1].op != "goto" || c[t - 1].target == t) { if (t != q.target) { q.target = t; } break; }
            q.target = c[t - 1].target;
            count("jump to jump");
            changed = true;
        }
    }
    for (size_t i = 0; i < c.size(); ++i) {               // if c goto L1; goto L2; L1:  ->  if !c goto L2
        Quad& q = c[i];
        if (q.op != "if" || (q.ty && q.ty->isFloat())) continue;   // floats: NaN makes !(a < b) differ from a >= b
        int g = nextReal(c, (int)i + 2);
        if (g > (int)c.size() || c[g - 1].op != "goto" || isTarget(g, c)) continue;
        if (nextReal(c, g + 1) != nextReal(c, q.target)) continue;
        q.result = inverse(q.result.empty() ? "!=" : q.result);
        if (q.arg2.empty()) q.arg2 = "0";
        q.target = c[g - 1].target;
        c[g - 1].op = "nop";
        count("inverted branch");
        changed = true;
    }
    for (size_t i = 0; i < c.size(); ++i) {               // goto (or if) to the next instruction
        Quad& q = c[i];
        if ((q.op == "goto" || q.op == "if") && nextReal(c, q.target) == nextReal(c, (int)i + 2)) {
            q.op = "nop";
            count("jump to next instruction removed");
            changed = true;
        }
    }
    return changed;
}

// removes the nops and renumbers the jump targets
void compact(vector<Quad>& c) {
    vector<int> newNumber(c.size() + 2, 0);
    int n = 0;
    for (size_t i = 0; i < c.size(); ++i) if (c[i].op != "nop") newNumber[i + 1] = ++n;
    int next = n + 1;
    for (int i = (int)c.size() + 1; i >= 1; --i) {       // a removed instruction: the next one kept
        if (i <= (int)c.size() && c[i - 1].op != "nop") next = newNumber[i];
        else newNumber[i] = next;
    }
    vector<Quad> out;
    for (auto& q : c) {
        if (q.op == "nop") continue;
        Quad k = q;
        if (k.op == "goto" || k.op == "if") k.target = k.target >= 1 && k.target <= (int)c.size() + 1 ? newNumber[k.target] : n + 1;
        out.push_back(k);
    }
    c = out;
}

// ---- 10: temporaries no longer used leave the frame; offsets are laid out again
void pruneSymbols() {
    std::set<string> used;
    for (auto& q : F->code.code) {
        forNames(q, [&](const string& x) { used.insert(x); });
        string d = defOf(q);
        if (!d.empty()) used.insert(d);
    }
    vector<icg::Sym> kept;
    int removed = 0;
    for (auto& s : F->syms) {
        if (s.kind == "temp" && !used.count(s.ir)) { ++removed; continue; }
        kept.push_back(s);
    }
    if (removed) count("unused temporaries removed", removed);
    int off = 0;
    for (auto& s : kept) {
        off = icg::alignUp(off, std::max(1, alignOf(s.type)));
        s.offset = off;
        off += std::max(1, sizeOf(s.type));
    }
    F->syms = kept;
    F->frame = icg::alignUp(off, 4);
}

} // namespace

// Optimises every function: the passes are repeated until none of them
// changes anything (at most 20 rounds), then the code is compacted.
void optimizeTAC() {
    stats = Stats();
    for (auto& f : icg::outputs) {
        F = &f;
        syms.clear();
        for (auto& s : f.syms) syms[s.ir] = &s;
        findTracked();
        vector<Quad>& c = f.code.code;
        stats.tacBefore += (int)c.size();
        for (int round = 0; round < 20; ++round) {
            bool changed = false;
            changed |= simplify(c);
            changed |= propagate(c);
            changed |= constantConditions(c);
            changed |= forwardCopies(c);
            changed |= deadCode(c);
            changed |= jumps(c);
            compact(c);
            if (!changed) break;
        }
        pruneSymbols();
        stats.tacAfter += (int)c.size();
    }
    F = nullptr;
}

} // namespace opt
