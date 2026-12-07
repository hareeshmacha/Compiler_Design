// Generator state, scopes, temporaries and error reporting.
#include "gen.hpp"

namespace icg {

vector<string> errors;
std::map<string, Type*> typedefs;
std::map<string, long long> enumConsts;
std::map<string, FuncInfo> funcs;
std::map<string, vector<FuncInfo>> overloadSets;            // key: source name ("f", "Car::drive")
vector<Sym> globals;
vector<std::map<string, Sym>> scopes;        // [0] = global scope
vector<FuncOut> outputs;
vector<PendingBody> pending;

// current function
QuadList* Q = nullptr;
FuncOut* F = nullptr;
int tempCount = 0;
int frameOffset = 0;
string curFunc, curClass;
Type* curRet = nullptr;
std::map<string, int> irNames;
std::map<string, int> labels;
vector<GotoRef> gotos;

vector<JumpCtx> jumpStack;
vector<SwitchCtx> switchStack;

void error(Node* n, const string& msg) {
    string text = "Line " + std::to_string(n ? n->line : 0) + ": " + msg;
    for (auto& e : errors) if (e == text) return;           // already reported (checked in both passes)
    errors.push_back(text);
}

bool isNumber(const string& s) {
    if (s.empty()) return false;
    size_t i = (s[0] == '-') ? 1 : 0;
    if (i == s.size()) return false;
    for (; i < s.size(); ++i) if (!isdigit((unsigned char)s[i])) return false;
    return true;
}

Val constant(long long v, Type* t) {
    Val r; r.place = std::to_string(v); r.type = t ? t : basic(Type::INT); r.isConst = true; r.value = v;
    return r;
}


const Sym* lookup(const string& name) {
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
        auto f = it->find(name);
        if (f != it->end()) return &f->second;
    }
    return nullptr;
}

int alignUp(int x, int a) { return a <= 1 ? x : (x + a - 1) / a * a; }

Sym& declareLocal(const string& src, Type* t, const string& kind, Node* where) {
    if (scopes.back().count(src))
        error(where, "redeclaration of '" + src + "' in the same scope");
    string ir = src;
    // keep IR names unique in the function, and clear of temporaries t1, t2 ...
    bool looksLikeTemp = src.size() > 1 && src[0] == 't' && isNumber(src.substr(1));
    // a local with the name of a global gets its own IR name, so the IR can
    // still refer to the global elsewhere in the function
    if (kind == "local" && irNames[src] == 0 && scopes[0].count(src)) irNames[src] = 1;
    int n = irNames[src]++;
    if (n > 0) ir = src + "." + std::to_string(n);
    else if (looksLikeTemp) ir = src + "_";
    Sym s; s.src = src; s.ir = ir; s.kind = kind; s.type = t;
    frameOffset = alignUp(frameOffset, alignOf(t));
    s.offset = frameOffset;
    frameOffset += sizeOf(t);
    F->syms.push_back(s);
    scopes.back()[src] = s;
    return scopes.back()[src];
}

string newTemp(Type* t) {
    string name = "t" + std::to_string(++tempCount);
    Sym s; s.src = name; s.ir = name; s.kind = "temp"; s.type = t;
    frameOffset = alignUp(frameOffset, alignOf(t));
    s.offset = frameOffset;
    frameOffset += sizeOf(t);
    F->syms.push_back(s);
    return name;
}

void typed(Type* t) { if (Q && !Q->code.empty()) Q->code.back().ty = t; }

// value of a op b for integer constants of type t (wrapping like the target
// machine); ok = false when the operation cannot be done at compile time
long long eval(const string& op, long long a, long long b, Type* t, bool& ok) {
    ok = true;
    bool u = t->isUnsigned;
    int bits = sizeOf(t) * 8;
    unsigned long long ua = (unsigned long long)a, ub = (unsigned long long)b;
    if (op == "+") return (long long)(ua + ub);
    if (op == "-") return (long long)(ua - ub);
    if (op == "*") return (long long)(ua * ub);
    if (op == "&") return a & b;
    if (op == "|") return a | b;
    if (op == "^") return a ^ b;
    if (op == "/" || op == "%") {
        if (b == 0) { ok = false; return 0; }
        if (u) return op == "/" ? (long long)(ua / ub) : (long long)(ua % ub);
        if (b == -1) return op == "/" ? (long long)(0 - ua) : 0;
        return op == "/" ? a / b : a % b;
    }
    if (op == "<<" || op == ">>") {
        if (b < 0 || b >= bits) { ok = false; return 0; }
        if (op == "<<") return (long long)(ua << b);
        return u ? (long long)(ua >> b) : (a >> b);
    }
    // comparisons give 0 or 1
    bool r;
    if (u) r = op == "<" ? ua < ub : op == ">" ? ua > ub : op == "<=" ? ua <= ub : op == ">=" ? ua >= ub : op == "==" ? ua == ub : ua != ub;
    else   r = op == "<" ? a < b : op == ">" ? a > b : op == "<=" ? a <= b : op == ">=" ? a >= b : op == "==" ? a == b : a != b;
    return r;
}

} // namespace icg
