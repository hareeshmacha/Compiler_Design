#include "tac.hpp"
#include <iomanip>

int QuadList::emit(const std::string& op, const std::string& a1, const std::string& a2,
                   const std::string& res) {
    Quad q;
    q.op = op; q.arg1 = a1; q.arg2 = a2; q.result = res;
    code.push_back(q);
    return (int)code.size();
}

// Conditional jump: op "if"  -> if a1 rel a2 goto _   (rel empty: if a1 goto _)
// Unconditional:    op "goto" -> goto _
int QuadList::emitJump(const std::string& op, const std::string& a1, const std::string& a2,
                       const std::string& rel) {
    Quad q;
    q.op = op; q.arg1 = a1; q.arg2 = a2; q.result = rel;
    code.push_back(q);
    return (int)code.size();
}

std::vector<int> QuadList::merge(const std::vector<int>& a, const std::vector<int>& b) {
    std::vector<int> r = a;
    r.insert(r.end(), b.begin(), b.end());
    return r;
}

void QuadList::backpatch(const std::vector<int>& list, int target) {
    for (int i : list) code[i - 1].target = target;
}

static std::string tgt(int t) { return t < 0 ? "_" : std::to_string(t); }

std::string Quad::text() const {
    if (op == "=")        return result + " = " + arg1;
    if (op == "uminus")   return result + " = - " + arg1;
    if (op == "~")        return result + " = ~ " + arg1;
    if (op == "cast")     return result + " = (" + arg2 + ") " + arg1;
    if (op == "addr")     return result + " = &" + arg1;
    if (op == "load")     return result + " = *" + arg1;
    if (op == "store")    return "*" + result + " = " + arg1;
    if (op == "iload")    return result + " = " + arg1 + "[" + arg2 + "]";
    if (op == "istore")   return result + "[" + arg2 + "] = " + arg1;
    if (op == "goto")     return "goto " + tgt(target);
    if (op == "if")       return "if " + arg1 + (result.empty() ? "" : " " + result + " " + arg2) + " goto " + tgt(target);
    if (op == "param")    return "param " + arg1;
    if (op == "call")     return (result.empty() ? "" : result + " = ") + "call " + arg1 + ", " + arg2;
    if (op == "return")   return arg1.empty() ? "return" : "return " + arg1;
    if (op == "vaarg")    return result + " = va_arg " + arg1 + ", " + arg2;
    if (op == "vastart")  return "va_start " + arg1 + ", " + arg2;
    if (op == "vaend")    return "va_end " + arg1;
    if (op == "nop")      return "nop";
    // binary operator
    return result + " = " + arg1 + " " + op + " " + arg2;
}

void QuadList::print(std::ostream& out) const {
    for (size_t i = 0; i < code.size(); ++i)
        out << "  " << std::setw(4) << (i + 1) << ":  " << code[i].text() << "\n";
}
