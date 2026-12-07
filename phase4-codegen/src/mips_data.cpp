// Data section: global and static variables with their initial values,
// string literals and floating-point constants.
#include "mips.hpp"
#include <cstring>
#include <cstdio>
#include <cmath>
#include <algorithm>

namespace mips {

static vector<std::pair<string, string>> strings;            // label, literal
static std::map<string, string> stringIndex;                 // literal -> label
static vector<std::pair<string, string>> floats;             // label, directive
static std::map<string, string> floatIndex;

string stringLabel(const string& literal) {
    auto it = stringIndex.find(literal);
    if (it != stringIndex.end()) return it->second;
    string l = "str_" + std::to_string(strings.size() + 1);
    strings.push_back({l, literal});
    stringIndex[literal] = l;
    return l;
}

// shortest text that reads back as exactly the same value (3.14159, not 3.1415899999999999)
static string numberText(double v, bool isDouble) {
    char buf[64];
    for (int digits = isDouble ? 15 : 6; ; ++digits) {
        snprintf(buf, sizeof buf, "%.*g", digits, v);
        double back = std::strtod(buf, nullptr);
        if ((isDouble ? back == v : (float)back == (float)v) || digits >= 17) break;
    }
    string t = buf;
    if (t.find_first_of(".eEni") == string::npos) t += ".0";      // 5 -> 5.0
    return t;
}

string floatLabel(double v, bool isDouble) {
    string key = (isDouble ? ".double " : ".float  ") + numberText(v, isDouble);
    auto it = floatIndex.find(key);
    if (it != floatIndex.end()) return it->second;
    string l = (isDouble ? "dbl_" : "flt_") + std::to_string(floats.size() + 1);
    floats.push_back({l, key});
    floatIndex[key] = l;
    return l;
}

// bytes of a string literal, escapes decoded
static vector<int> stringBytes(const string& literal) {
    vector<int> b;
    for (auto& c : icg::stringChars(literal)) b.push_back(icg::charValue(c) & 0xff);
    return b;
}

// .asciiz "..." when every character can be written plainly, otherwise .byte
static string stringDirective(const string& literal) {
    vector<int> bytes = stringBytes(literal);
    string s;
    bool plain = true;
    for (int c : bytes) {
        if (c == '\n') s += "\\n";
        else if (c == '\t') s += "\\t";
        else if (c == '"') s += "\\\"";
        else if (c == '\\') s += "\\\\";
        else if (c >= 32 && c < 127) s += (char)c;
        else plain = false;
    }
    if (plain) return ".asciiz \"" + s + "\"";
    string d = ".byte ";
    for (int c : bytes) d += std::to_string(c) + ", ";
    return d + "0";
}

static int log2Align(int a) { return a >= 8 ? 3 : a >= 4 ? 2 : a >= 2 ? 1 : 0; }

// one scalar initial value
static string itemDirective(const icg::DataItem& it, const string& owner) {
    Type* t = it.type;
    const string& x = it.text;
    switch (clsOf(t)) {
        case S: case D: {
            double v = isIntLiteral(x) ? (double)intLiteral(x) : std::strtod(x.c_str(), nullptr);
            return (clsOf(t) == D ? ".double " : ".float  ") + numberText(v, clsOf(t) == D);
        }
        case L: {
            long long v = isFloatLiteral(x) ? (long long)std::strtod(x.c_str(), nullptr) : intLiteral(x);
            return ".word  " + std::to_string((int)(v & 0xffffffffLL)) + ", " + std::to_string((int)((unsigned long long)v >> 32));
        }
        default: break;
    }
    string value;
    if (x.empty()) value = "0";
    else if (x[0] == '"') value = stringLabel(x);
    else if (x[0] == '&' && x.find('+') != string::npos) value = "0";   // &a[2]: filled in by the startup code
    else if (x[0] == '&') value = globalLabel(x.substr(1));
    else if (isIntLiteral(x)) value = std::to_string((int)intLiteral(x));
    else if (isFloatLiteral(x)) value = std::to_string((int)(long long)std::strtod(x.c_str(), nullptr));
    else { errors.push_back("initial value '" + x + "' of " + owner + " is not supported"); value = "0"; }
    int sz = sizeOf(t);
    if (isIntLiteral(x)) {                                  // .byte / .half take signed values
        long long v = intLiteral(x);
        if (t->kind == Type::BOOL) v = v != 0;
        else if (sz == 1) v = (signed char)v;
        else if (sz == 2) v = (short)v;
        value = std::to_string((int)v);
    }
    return (sz == 1 ? ".byte  " : sz == 2 ? ".half  " : ".word  ") + value;
}

void emitData(std::ostream& o) {
    o << "\t.data\n";
    if (!icg::globals.empty()) o << "# ---- global and static variables\n";
    for (auto& g : icg::globals) {
        int size = sizeOf(g.type);
        o << "\t.align " << log2Align(alignOf(g.type)) << "\n";
        o << globalLabel(g.ir) << ":" << string(g.ir.size() < 20 ? 20 - g.ir.size() : 1, ' ')
          << "# " << g.kind << " " << g.type->str() << " " << g.src << "\n";
        vector<icg::DataItem> items = g.data;
        std::sort(items.begin(), items.end(), [](const icg::DataItem& a, const icg::DataItem& b) { return a.offset < b.offset; });
        int pos = 0;
        for (auto& it : items) {
            if (it.offset < pos) continue;                         // a union: the first value written wins
            if (it.offset > pos) o << "\t.space " << it.offset - pos << "\n";
            o << "\t" << itemDirective(it, g.src) << "\n";
            pos = it.offset + sizeOf(it.type);
        }
        if (pos < size) o << "\t.space " << size - pos << "\n";
    }
    if (!strings.empty()) o << "# ---- string literals\n";
    for (auto& [l, lit] : strings) o << l << ":\t" << stringDirective(lit) << "\n";
    if (!floats.empty()) o << "# ---- floating-point constants\n";
    for (auto& [l, d] : floats) {
        if (d.rfind(".double", 0) == 0) o << "\t.align 3\n";
        else o << "\t.align 2\n";
        o << l << ":\t" << d << "\n";
    }
}

} // namespace mips
