// Peephole optimisation of the generated MIPS (see include/optimize.hpp).
//
// Works on the text of the translated functions, line by line. Lines are
// instructions ("\tlw $t0, 8($fp)"), labels ("f_main_L4:") or comments (the
// TAC of each block). Comments are skipped; labels end every straight-line
// stretch, because another path may jump there.
#include "optimize.hpp"
#include <sstream>
#include <vector>
#include <set>

namespace opt {

using std::string;
using std::vector;

namespace {

struct Line {
    string text;
    bool removed = false;
    string op;                  // mnemonic, "" for labels / comments
    vector<string> args;        // operands
    bool label = false;
};

string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t");
    return a == string::npos ? "" : s.substr(a, b - a + 1);
}

Line parse(const string& text) {
    Line l;
    l.text = text;
    if (text.empty() || text[0] == '#') return l;
    if (text[0] != '\t') { l.label = text.find(':') != string::npos; return l; }
    if (text.size() > 1 && (text[1] == '\t' || text[1] == '#' || text[1] == '.')) return l;   // comment or directive
    string body = text.substr(1);
    size_t hash = body.find('#');
    if (hash != string::npos) body = body.substr(0, hash);
    std::istringstream in(body);
    in >> l.op;
    string rest;
    std::getline(in, rest);
    std::stringstream ops(rest);
    string a;
    while (std::getline(ops, a, ',')) if (!trim(a).empty()) l.args.push_back(trim(a));
    return l;
}

string instr(const string& op, const string& args, const string& comment) {
    string s = "\t" + op + string(op.size() < 5 ? 5 - op.size() : 1, ' ') + args;
    return s + string(s.size() < 29 ? 29 - s.size() : 1, ' ') + "# " + comment;
}

bool isBranch(const string& op) {
    static const std::set<string> b = {"beq", "bne", "blt", "bgt", "ble", "bge", "bltu", "bgtu", "bleu", "bgeu",
                                       "beqz", "bnez", "bltz", "bgtz", "blez", "bgez", "bc1t", "bc1f"};
    return b.count(op) > 0;
}

// is `s` of the form N($fp)? sets n
bool frameSlot(const string& s, int& n) {
    size_t p = s.find("($fp)");
    if (p == string::npos || p + 5 != s.size()) return false;
    try { n = std::stoi(s.substr(0, p)); } catch (...) { return false; }
    return true;
}

// registers written by an instruction
vector<string> written(const Line& l) {
    const string& op = l.op;
    if (l.args.empty()) return {};
    if (op == "sw" || op == "sb" || op == "sh" || op == "swc1" || isBranch(op) || op == "j" || op == "jr" ||
        op == "mult" || op == "multu" || op == "div" || op == "divu" || op.rfind("c.", 0) == 0) return {};
    if (op == "mtc1") return {l.args.size() > 1 ? l.args[1] : ""};
    const string& d = l.args[0];
    if (op.find(".d") != string::npos && d.size() > 2 && d[1] == 'f') {   // double: a register pair
        int r = std::stoi(d.substr(2));
        return {"$f" + std::to_string(r & ~1), "$f" + std::to_string(r | 1)};
    }
    return {d};
}

bool sameRegister(const string& a, const string& b) { return a == b; }

int nextInstr(const vector<Line>& v, size_t i) {          // next instruction or label after i
    for (size_t k = i + 1; k < v.size(); ++k) if (!v[k].removed && (v[k].label || !v[k].op.empty())) return (int)k;
    return -1;
}

bool endsGroup(const vector<Line>& v, size_t i) {          // next non-blank line is a TAC comment or a label
    for (size_t k = i + 1; k < v.size(); ++k) {
        if (v[k].removed) continue;
        if (v[k].label || v[k].text.rfind("\t\t", 0) == 0 || v[k].text.empty()) return true;
        if (v[k].text[0] == '#') continue;
        return false;
    }
    return true;
}

} // namespace

// Applies the peephole rules and returns the improved text.
// Long because it holds the four rules, each a short loop over the lines.
string peephole(const string& asmText) {
    vector<Line> v;
    std::istringstream in(asmText);
    string text;
    while (std::getline(in, text)) v.push_back(parse(text));

    // d. "li $r, 0" + branch on $r  ->  branch on $zero
    for (size_t i = 0; i < v.size(); ++i) {
        if (v[i].op != "li" || v[i].args.size() != 2 || v[i].args[1] != "0") continue;
        int b = nextInstr(v, i);
        if (b < 0 || !isBranch(v[b].op) || !endsGroup(v, b)) continue;
        bool used = false;
        for (auto& a : v[b].args) if (a == v[i].args[0]) { a = "$zero"; used = true; }
        if (!used) continue;
        string args;
        for (size_t k = 0; k < v[b].args.size(); ++k) args += (k ? ", " : "") + v[b].args[k];
        v[b].text = instr(v[b].op, args, "compare with $zero");
        v[i].removed = true;
        stats.mipsRemoved++;
        stats.applied["peephole: compare with $zero"]++;
    }

    // e. "li $r, K" + "addu/subu/and/or/xor/sllv/srav/srlv d, s, $r" -> one
    //    instruction with K as its immediate operand, when $r is not read
    //    again in the same block
    for (size_t i = 0; i < v.size(); ++i) {
        if (v[i].removed || v[i].op != "li" || v[i].args.size() != 2) continue;
        long long k;
        try { size_t used; k = std::stoll(v[i].args[1], &used); if (used != v[i].args[1].size()) continue; } catch (...) { continue; }
        int a = nextInstr(v, i);
        if (a < 0 || v[a].label || v[a].args.size() != 3 || v[a].args[2] != v[i].args[0] || v[a].args[1] == v[i].args[0]) continue;
        const string& op = v[a].op;
        string imm;
        if (op == "addu" && k >= -32768 && k <= 32767) imm = "addiu";
        else if (op == "subu" && k > -32768 && k <= 32768) { imm = "addiu"; k = -k; }
        else if ((op == "and" || op == "or" || op == "xor") && k >= 0 && k <= 65535) imm = op == "and" ? "andi" : op == "or" ? "ori" : "xori";
        else if ((op == "sllv" || op == "srav" || op == "srlv") && k >= 0 && k <= 31) imm = op.substr(0, 3);
        if (imm.empty()) continue;
        bool readLater = false;                              // $r read again before the block ends?
        for (size_t j = a + 1; j < v.size() && !readLater; ++j) {
            if (v[j].removed) continue;
            if (v[j].label || v[j].text.rfind("\t\t", 0) == 0) break;
            if (v[j].op.empty()) continue;
            for (size_t x = 0; x < v[j].args.size(); ++x) {
                const string& arg = v[j].args[x];
                if (arg.find(v[i].args[0]) != string::npos && !(x == 0 && written(v[j]).size() && written(v[j])[0] == arg)) readLater = true;
            }
            if (!written(v[j]).empty() && written(v[j])[0] == v[i].args[0]) break;   // overwritten first
        }
        if (readLater) continue;
        v[a].text = instr(imm, v[a].args[0] + ", " + v[a].args[1] + ", " + std::to_string(k), "immediate operand");
        v[a].op = imm;
        v[a].args[2] = std::to_string(k);
        v[i].removed = true;
        stats.mipsRemoved++;
        stats.applied["peephole: immediate operand"]++;
    }

    // b, c. jump to the very next line, move to itself
    for (size_t i = 0; i < v.size(); ++i) {
        if (v[i].removed) continue;
        if (v[i].op == "j" && v[i].args.size() == 1) {
            int n = nextInstr(v, i);
            if (n >= 0 && v[n].label && trim(v[n].text) == v[i].args[0] + ":") {
                v[i].removed = true; stats.mipsRemoved++; stats.applied["peephole: jump to next line"]++;
            }
        }
        if (v[i].op == "move" && v[i].args.size() == 2 && v[i].args[0] == v[i].args[1]) {
            v[i].removed = true; stats.mipsRemoved++; stats.applied["peephole: move to itself"]++;
        }
    }

    // a. redundant loads: remember which register holds the value of each
    //    frame slot, from stores and loads; forget at labels, calls and when
    //    the register or the memory changes
    std::map<int, std::pair<string, char>> slot;              // offset -> register, 'w' / 'f'
    auto forgetRegister = [&](const string& r) {
        for (auto it = slot.begin(); it != slot.end();) it = sameRegister(it->second.first, r) ? slot.erase(it) : std::next(it);
    };
    auto forgetMemory = [&](int off, int size) {
        for (auto it = slot.begin(); it != slot.end();)
            it = (it->first < off + size && off < it->first + 4) ? slot.erase(it) : std::next(it);
    };
    for (size_t i = 0; i < v.size(); ++i) {
        Line& l = v[i];
        if (l.removed) continue;
        if (l.label) { slot.clear(); continue; }
        if (l.op.empty()) continue;
        const string& op = l.op;
        int n;
        if ((op == "lw" || op == "lwc1") && l.args.size() == 2 && frameSlot(l.args[1], n)) {
            char kind = op == "lw" ? 'w' : 'f';
            auto it = slot.find(n);
            if (it != slot.end() && it->second.second == kind) {
                string held = it->second.first, dest = l.args[0];
                if (held == dest) l.removed = true;
                else l.text = instr(kind == 'w' ? "move" : "mov.s", dest + ", " + held, "reuse value of " + l.args[1]);
                stats.mipsRemoved += held == dest;
                stats.applied["peephole: redundant load"]++;
                if (held != dest) { forgetRegister(dest); }
                continue;
            }
            forgetRegister(l.args[0]);
            slot[n] = {l.args[0], kind};
            continue;
        }
        if (op == "sw" || op == "swc1" || op == "sb" || op == "sh") {
            if (l.args.size() == 2 && frameSlot(l.args[1], n)) {
                forgetMemory(n, op == "sb" ? 1 : op == "sh" ? 2 : 4);
                if (op == "sw" || op == "swc1") slot[n] = {l.args[0], op == "sw" ? 'w' : 'f'};
            } else slot.clear();                              // through a pointer: may be any slot
            continue;
        }
        if (op == "jal" || op == "jalr" || op == "syscall" || op == "j" || op == "jr") { slot.clear(); continue; }
        for (auto& r : written(l)) {
            if (r == "$fp") slot.clear();                     // slots are relative to $fp
            else forgetRegister(r);
        }
    }

    string out;
    for (auto& l : v) if (!l.removed) out += l.text + "\n";
    return out;
}

} // namespace opt
