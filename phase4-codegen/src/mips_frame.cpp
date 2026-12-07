// Stack frames, the place of every name, and moving values between memory
// and registers (with conversions between types).
//
// Frame of a function (the stack grows downwards):
//
//        higher addresses
//      +----------------------+
//      | argument n           |  <- pushed by the caller (see mips_call.cpp)
//      | ...                  |
//      | argument 1           |  <- $fp + size
//      +----------------------+
//      | locals and temps     |  <- $fp + 8 ... $fp + size - 1
//      | saved $fp            |  <- $fp + 4
//      | saved $ra            |  <- $fp + 0 = $sp
//      +----------------------+
//        lower addresses
#include "mips.hpp"
#include <cstdlib>
#include <cmath>

namespace mips {

std::ostringstream out;
FrameInfo* frame = nullptr;
std::map<string, const icg::Sym*> globalSyms;
std::set<string> userFunctions;
std::set<string> runtimeUsed;
vector<string> errors;

static int labelCount = 0;

void emit(const string& instr, const string& comment) {
    out << "\t" << instr;
    if (!comment.empty()) out << string(instr.size() < 28 ? 28 - instr.size() : 1, ' ') << "# " << comment;
    out << "\n";
}

void label(const string& name) { out << name << ":\n"; }

string newLabel() { return "_L" + std::to_string(++labelCount); }

string wreg(int slot) { return slot == 0 ? "$t0" : slot == 1 ? "$t2" : "$t4"; }
string hreg(int slot) { return slot == 0 ? "$t1" : slot == 1 ? "$t3" : "$t5"; }
string freg(int slot) { return slot == 0 ? "$f0" : slot == 1 ? "$f2" : "$f4"; }

// IR names may contain '.' and '~' (Point.move, f.k, Account.~Account)
string mangle(const string& ir) {
    string m;
    for (char c : ir) {
        if (c == '.') m += "__";
        else if (c == '~') m += "D_";
        else m += c;
    }
    return m;
}
string funcLabel(const string& ir) { return "f_" + mangle(ir); }
string globalLabel(const string& ir) { return "g_" + mangle(ir); }

Cls clsOf(Type* t) {
    if (!t) return W;
    switch (t->kind) {
        case Type::LLONG:  return L;
        case Type::FLOAT:  return S;
        case Type::DOUBLE: return D;
        case Type::RECORD: case Type::ARRAY: return BLK;
        default: return W;
    }
}

int slotSize(Type* t) {
    Cls c = clsOf(t);
    if (c == L || c == D) return 8;
    if (c == BLK) return (sizeOf(t) + 3) / 4 * 4;
    return 4;
}

int slotAlign(Type* t) {
    Cls c = clsOf(t);
    if (c == L || c == D) return 8;
    if (c == BLK) return alignOf(t) >= 8 ? 8 : 4;
    return 4;
}

// ---- names and literals

static const icg::Sym* findSym(const string& name) {
    if (frame) {
        auto it = frame->syms.find(name);
        if (it != frame->syms.end()) return it->second;
    }
    auto g = globalSyms.find(name);
    return g == globalSyms.end() ? nullptr : g->second;
}

bool isSymbol(const string& name) { return findSym(name) != nullptr; }

Type* typeOfName(const string& name) {
    const icg::Sym* s = findSym(name);
    return s ? s->type : nullptr;
}

bool isIntLiteral(const string& s) {
    if (s.empty()) return false;
    if (s[0] == '\'') return true;
    return icg::isNumber(s);
}

bool isFloatLiteral(const string& s) {
    if (s.empty() || s[0] == '"' || s[0] == '\'') return false;
    size_t i = s[0] == '-' ? 1 : 0;
    if (i >= s.size() || !(isdigit((unsigned char)s[i]) || s[i] == '.')) return false;
    return s.find_first_of(".eE") != string::npos;
}

long long intLiteral(const string& s) {
    if (s[0] == '\'') {
        long long v = icg::charValue(s);
        if (icg::stringChars(s).size() == 1) v = (signed char)v;      // 'a', '\xff' is -1 (char is signed)
        return v;
    }
    if (s[0] == '-') return std::stoll(s);
    return (long long)std::stoull(s);
}

Type* literalTypeOf(const string& s) {
    if (s.empty()) return basic(Type::INT);
    if (s[0] == '"') return pointerTo(basic(Type::CHAR));
    if (s[0] == '\'') return basic(Type::CHAR);
    if (isFloatLiteral(s)) return basic(Type::DOUBLE);
    if (isIntLiteral(s)) {
        long long v = intLiteral(s);
        return (v >= -2147483648LL && v <= 4294967295LL) ? basic(Type::INT) : basic(Type::LLONG);
    }
    return basic(Type::INT);
}

// ---- frame layout

void layoutFrame(const icg::FuncOut& f) {
    frame->label = funcLabel(f.name);
    frame->retLabel = frame->label + "_ret";
    frame->ret = f.ret;
    int off = 8;                                   // 0: saved $ra, 4: saved $fp
    int argOff = 0;
    for (auto& s : f.syms) {
        frame->syms[s.ir] = &s;
        if (s.kind == "param") {
            argOff = icg::alignUp(argOff, slotAlign(s.type));
            frame->param[s.ir] = argOff;
            frame->paramOrder.push_back(s.ir);
            argOff += slotSize(s.type);
        } else {
            off = icg::alignUp(off, std::max(1, alignOf(s.type)));
            frame->local[s.ir] = off;
            off += std::max(1, sizeOf(s.type));
        }
    }
    frame->size = icg::alignUp(off, 8);            // keeps $sp 8-byte aligned
}

static bool fits16(long long v) { return v >= -32768 && v <= 32767; }

// memory operand for variable `name` (+ extra bytes); may put an address in `scratch`
Mem memOf(const string& name, int extra, const string& scratch) {
    int off;
    if (frame && frame->local.count(name)) off = frame->local[name] + extra;
    else if (frame && frame->param.count(name)) off = frame->size + frame->param[name] + extra;
    else if (globalSyms.count(name)) {
        emit("la   " + scratch + ", " + globalLabel(name), name);
        return {extra, scratch};
    } else {
        errors.push_back("unknown variable '" + name + "' in " + (frame ? frame->label : "?"));
        return {0, "$zero"};
    }
    if (fits16(off) && fits16(off + 8)) return {off, "$fp"};
    emit("li   " + scratch + ", " + std::to_string(off));
    emit("addu " + scratch + ", " + scratch + ", $fp");
    return {0, scratch};
}

void addressInto(const string& reg, const string& name) {
    if (frame && (frame->local.count(name) || frame->param.count(name))) {
        int off = frame->local.count(name) ? frame->local[name] : frame->size + frame->param[name];
        if (fits16(off)) emit("addiu " + reg + ", $fp, " + std::to_string(off), "&" + name);
        else { emit("li   " + reg + ", " + std::to_string(off)); emit("addu " + reg + ", " + reg + ", $fp", "&" + name); }
    } else if (globalSyms.count(name)) {
        emit("la   " + reg + ", " + globalLabel(name), "&" + name);
    } else {
        errors.push_back("cannot take the address of '" + name + "'");
    }
}

// ---- memory <-> registers

void loadMem(Type* t, const Mem& m, int slot) {
    switch (clsOf(t)) {
        case W: {
            string op = "lw  ";
            if (t->kind == Type::CHAR) op = t->isUnsigned ? "lbu " : "lb  ";
            else if (t->kind == Type::BOOL) op = "lbu ";
            else if (t->kind == Type::SHORT) op = t->isUnsigned ? "lhu " : "lh  ";
            emit(op + " " + wreg(slot) + ", " + m.str());
            break;
        }
        case L:
            emit("lw   " + wreg(slot) + ", " + m.str(), "low word");
            emit("lw   " + hreg(slot) + ", " + m.str(4), "high word");
            break;
        case S:
            emit("lwc1 " + freg(slot) + ", " + m.str());
            break;
        case D:      // two lwc1: little-endian, the low word is at the lower address
            emit("lwc1 " + freg(slot) + ", " + m.str());
            emit("lwc1 $f" + std::to_string(std::stoi(freg(slot).substr(2)) + 1) + ", " + m.str(4));
            break;
        case BLK:
            errors.push_back("internal: loadMem of a struct");
    }
}

void storeMem(Type* t, const Mem& m, int slot) {
    switch (clsOf(t)) {
        case W: {
            int sz = sizeOf(t);
            string op = sz == 1 ? "sb  " : sz == 2 ? "sh  " : "sw  ";
            emit(op + " " + wreg(slot) + ", " + m.str());
            break;
        }
        case L:
            emit("sw   " + wreg(slot) + ", " + m.str());
            emit("sw   " + hreg(slot) + ", " + m.str(4));
            break;
        case S:
            emit("swc1 " + freg(slot) + ", " + m.str());
            break;
        case D:
            emit("swc1 " + freg(slot) + ", " + m.str());
            emit("swc1 $f" + std::to_string(std::stoi(freg(slot).substr(2)) + 1) + ", " + m.str(4));
            break;
        case BLK:
            errors.push_back("internal: storeMem of a struct");
    }
}

void callHelper(const string& routine) {
    runtimeUsed.insert(routine);
    emit("jal  " + routine);
}

static void loadConstant(double v, Type* want, int slot) {
    bool dbl = clsOf(want) == D;
    emit("la   $t8, " + floatLabel(v, dbl));
    loadMem(dbl ? basic(Type::DOUBLE) : basic(Type::FLOAT), {0, "$t8"}, slot);
}

// Loads an operand into the registers of `slot` as a value of type `want`
// (more than 30 lines): variables (with conversion if their type differs),
// string literals, function names, integer and floating-point literals.
void loadVal(const string& x, Type* want, int slot) {
    if (!want) want = basic(Type::INT);
    if (isSymbol(x)) {
        Type* have = typeOfName(x);
        if (have->kind == Type::ARRAY) { addressInto(wreg(slot), x); return; }
        if (have->kind == Type::REF) have = pointerTo(have->base);
        loadMem(have, memOf(x, 0, "$t8"), slot);
        if (clsOf(have) != clsOf(want) || (want->kind == Type::BOOL && have->kind != Type::BOOL))
            convertSlot(have, want, slot);
        return;
    }
    if (x.empty()) { errors.push_back("internal: empty operand"); return; }
    if (x[0] == '"') { emit("la   " + wreg(slot) + ", " + stringLabel(x), "string"); return; }
    if (isIntLiteral(x)) {
        long long v = intLiteral(x);
        switch (clsOf(want)) {
            case W: emit("li   " + wreg(slot) + ", " + std::to_string((int)v), x); break;
            case L:
                emit("li   " + wreg(slot) + ", " + std::to_string((int)(v & 0xffffffffLL)), x + " (low)");
                emit("li   " + hreg(slot) + ", " + std::to_string((int)((unsigned long long)v >> 32)), x + " (high)");
                break;
            default: loadConstant((double)v, want, slot);
        }
        return;
    }
    if (isFloatLiteral(x)) {
        double v = std::strtod(x.c_str(), nullptr);
        Cls c = clsOf(want);
        if (c == S || c == D) loadConstant(v, want, slot);
        else if (c == L) {
            long long iv = (long long)v;
            emit("li   " + wreg(slot) + ", " + std::to_string((int)(iv & 0xffffffffLL)));
            emit("li   " + hreg(slot) + ", " + std::to_string((int)((unsigned long long)iv >> 32)));
        } else emit("li   " + wreg(slot) + ", " + std::to_string((int)(long long)v), x);
        return;
    }
    errors.push_back("unknown operand '" + x + "' in " + (frame ? frame->label : "?"));
}

void storeVal(const string& name, Type* t, int slot) {
    if (!isSymbol(name)) { errors.push_back("cannot store into '" + name + "'"); return; }
    Type* own = typeOfName(name);
    if (own->kind == Type::REF) own = pointerTo(own->base);
    if (clsOf(own) != clsOf(t)) convertSlot(t, own, slot);
    storeMem(own, memOf(name, 0, "$t8"), slot);
}

// truncate / extend an integer register to the width and signedness of `to`
static void fitInteger(Type* to, const string& r) {
    if (to->kind == Type::BOOL) { emit("sltu " + r + ", $zero, " + r, "bool: 0 or 1"); return; }
    if (to->kind == Type::CHAR) {
        if (to->isUnsigned) emit("andi " + r + ", " + r + ", 0xff");
        else { emit("sll  " + r + ", " + r + ", 24"); emit("sra  " + r + ", " + r + ", 24", "sign-extend char"); }
    } else if (to->kind == Type::SHORT) {
        if (to->isUnsigned) emit("andi " + r + ", " + r + ", 0xffff");
        else { emit("sll  " + r + ", " + r + ", 16"); emit("sra  " + r + ", " + r + ", 16", "sign-extend short"); }
    }
}

static string fpair(int slot) { return freg(slot); }

// Converts the value in the registers of `slot` from one type to another
// (more than 30 lines): to bool, between integer widths, int <-> long long,
// integers <-> float / double (unsigned handled), float <-> double, and
// long long <-> double through run-time helpers.
void convertSlot(Type* from, Type* to, int slot) {
    if (from->kind == Type::REF) from = pointerTo(from->base);
    if (to->kind == Type::REF) to = pointerTo(to->base);
    Cls cf = clsOf(from), ct = clsOf(to);
    string r = wreg(slot), h = hreg(slot), f = fpair(slot);
    if (cf == BLK || ct == BLK) { errors.push_back("cannot convert " + from->str() + " to " + to->str()); return; }

    if (to->kind == Type::BOOL) {                       // anything -> bool: value != 0
        if (cf == W) { fitInteger(to, r); return; }
        if (cf == L) { emit("or   " + r + ", " + r + ", " + h); emit("sltu " + r + ", $zero, " + r, "bool: 0 or 1"); return; }
        string skip = newLabel();
        emit("mtc1 $zero, $f6");
        if (cf == S) emit("c.eq.s " + f + ", $f6");
        else { emit("cvt.d.w $f6, $f6"); emit("c.eq.d " + f + ", $f6"); }
        emit("li   " + r + ", 0");
        emit("bc1t " + skip, "equal to 0.0: false");
        emit("li   " + r + ", 1");
        label(skip);
        return;
    }
    if (cf == W && ct == W) { fitInteger(to, r); return; }
    if (cf == W && ct == L) {
        bool zeroExtend = from->isUnsigned || from->kind == Type::PTR || from->kind == Type::BOOL;
        if (zeroExtend) emit("li   " + h + ", 0", "zero-extend to 64 bits");
        else emit("sra  " + h + ", " + r + ", 31", "sign-extend to 64 bits");
        return;
    }
    if (cf == L && ct == W) { fitInteger(to, r); return; }   // keep the low word
    if (cf == L && ct == L) return;
    if (cf == W && (ct == S || ct == D)) {
        emit("mtc1 " + r + ", " + f);
        emit("cvt.d.w " + f + ", " + f, "int -> double");
        if (from->isUnsigned && sizeOf(from) == 4) {         // 4294967295u: add 2^32 when it looked negative
            string ok = newLabel();
            emit("bgez " + r + ", " + ok);
            emit("la   $t8, " + floatLabel(4294967296.0, true));
            emit("lwc1 $f6, 0($t8)");
            emit("lwc1 $f7, 4($t8)");
            emit("add.d " + f + ", " + f + ", $f6", "unsigned: + 2^32");
            label(ok);
        }
        if (ct == S) emit("cvt.s.d " + f + ", " + f, "double -> float");
        return;
    }
    if ((cf == S || cf == D) && ct == W) {
        if (cf == S) emit("cvt.d.s " + f + ", " + f, "float -> double");
        if (to->isUnsigned && sizeOf(to) == 4) {             // values >= 2^31 do not fit trunc.w.d
            string small = newLabel(), done = newLabel();
            emit("la   $t8, " + floatLabel(2147483648.0, true));
            emit("lwc1 $f6, 0($t8)");
            emit("lwc1 $f7, 4($t8)");
            emit("c.lt.d " + f + ", $f6");
            emit("bc1t " + small);
            emit("sub.d " + f + ", " + f + ", $f6");
            emit("trunc.w.d $f6, " + f);
            emit("mfc1 " + r + ", $f6");
            emit("lui  $t6, 0x8000");
            emit("addu " + r + ", " + r + ", $t6", "+ 2^31");
            emit("j    " + done);
            label(small);
            emit("trunc.w.d $f6, " + f);
            emit("mfc1 " + r + ", $f6");
            label(done);
        } else {
            emit("trunc.w.d $f6, " + f, "double -> int (towards 0)");
            emit("mfc1 " + r + ", $f6");
        }
        fitInteger(to, r);
        return;
    }
    if (cf == S && ct == D) { emit("cvt.d.s " + f + ", " + f, "float -> double"); return; }
    if (cf == D && ct == S) { emit("cvt.s.d " + f + ", " + f, "double -> float"); return; }
    if (cf == S && ct == S) return;
    if (cf == D && ct == D) return;
    if (cf == L && (ct == S || ct == D)) {
        emit("move $a0, " + r);
        emit("move $a1, " + h);
        callHelper(from->isUnsigned ? "rt_ull2d" : "rt_ll2d");
        emit("mov.d " + f + ", $f12");
        if (ct == S) emit("cvt.s.d " + f + ", " + f);
        return;
    }
    if ((cf == S || cf == D) && ct == L) {
        if (cf == S) emit("cvt.d.s " + f + ", " + f);
        emit("mov.d $f12, " + f);
        callHelper(to->isUnsigned ? "rt_d2ull" : "rt_d2ll");
        emit("move " + r + ", $v0");
        emit("move " + h + ", $v1");
        return;
    }
}

// *dst = *src for sizeof(t) bytes; dst and src are registers holding addresses
void copyBlock(const string& dst, const string& src, Type* t) {
    int n = sizeOf(t);
    bool words = alignOf(t) >= 4 && n % 4 == 0;
    int step = words ? 4 : 1;
    string ld = words ? "lw  " : "lbu ", st = words ? "sw  " : "sb  ";
    if (n / step <= 8) {                                // short: unrolled
        for (int i = 0; i < n; i += step) {
            emit(ld + " $t6, " + std::to_string(i) + "(" + src + ")");
            emit(st + " $t6, " + std::to_string(i) + "(" + dst + ")");
        }
        return;
    }
    string loop = newLabel();
    emit("move $a0, " + src, "copy " + std::to_string(n) + " bytes");
    emit("move $a1, " + dst);
    emit("li   $a2, " + std::to_string(n / step));
    label(loop);
    emit(ld + " $t6, 0($a0)");
    emit(st + " $t6, 0($a1)");
    emit("addiu $a0, $a0, " + std::to_string(step));
    emit("addiu $a1, $a1, " + std::to_string(step));
    emit("addiu $a2, $a2, -1");
    emit("bgtz $a2, " + loop);
}

} // namespace mips
