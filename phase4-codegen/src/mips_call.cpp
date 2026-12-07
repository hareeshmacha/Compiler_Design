// The calling convention: param / call / return, function entry and exit,
// and variable arguments.
//
//  * The caller evaluates every argument (Phase 3 already did that before the
//    "param" instructions), makes room on the stack for all of them, stores
//    them left to right from 0($sp) upwards and jumps with jal.
//    Each argument takes a slot of 4 bytes; double and long long take 8
//    (8-byte aligned); a struct takes its size rounded up to 4.
//  * After the call the caller removes the arguments again.
//  * The result comes back in $v0 (int, pointer), $v0/$v1 (long long:
//    low/high) or $f0/$f1 (float, double). A struct result comes back as the
//    address of the value in $v0; the caller copies it at once.
//  * Because every argument is on the stack, one after the other, va_start
//    is just the address after the last named parameter and va_arg moves a
//    pointer along the slots.
#include "mips.hpp"

namespace mips {

static vector<std::pair<string, Type*>> pending;     // params waiting for their call

string runtimeName(const string& fn) {
    static const std::set<string> lib = {
        "printf", "scanf", "sprintf", "sscanf", "puts", "putchar", "getchar", "gets",
        "malloc", "calloc", "realloc", "free",
        "strlen", "strcpy", "strncpy", "strcat", "strncat", "strcmp", "strncmp", "strchr", "strstr", "strrev",
        "memset", "memcpy", "memcmp",
        "toupper", "tolower", "isdigit", "isalpha", "isalnum", "isspace", "isupper", "islower",
        "abs", "atoi", "atof", "exit", "rand", "srand", "system",
        "sqrt", "pow", "fabs", "floor", "ceil", "sin", "cos", "exp", "log"};
    return lib.count(fn) ? "rt_" + fn : "";
}

void genParam(const ::Quad& q) {
    Type* t = q.ty;
    if (!t) t = isSymbol(q.arg1) ? typeOfName(q.arg1) : literalTypeOf(q.arg1);
    if (t->kind == Type::REF) t = pointerTo(t->base);
    if (t->kind == Type::ARRAY) t = pointerTo(t->base);
    pending.push_back({q.arg1, t});
}

static void moveResult(const string& name) {          // name = value returned in $v0 / $f0
    Type* t = typeOfName(name);
    if (!t) { errors.push_back("unknown result '" + name + "'"); return; }
    if (t->kind == Type::REF) t = pointerTo(t->base);
    switch (clsOf(t)) {
        case W: emit("move $t0, $v0", "result"); break;
        case L: emit("move $t0, $v0", "result (low)"); emit("move $t1, $v1", "result (high)"); break;
        case S: case D: break;                        // already in $f0
        case BLK:
            addressInto("$t9", name);
            copyBlock("$t9", "$v0", t);
            return;
    }
    storeVal(name, t, 0);
}

// call f, n (more than 30 lines): takes the last n params, lays out the
// argument block, stores every argument (structs copied), jumps with jal
// removes the arguments and stores
// the result.
void genCall(const ::Quad& q) {
    int n = std::stoi(q.arg2);
    if (n > (int)pending.size()) { errors.push_back("internal: call without its params"); n = (int)pending.size(); }
    vector<std::pair<string, Type*>> args(pending.end() - n, pending.end());
    pending.resize(pending.size() - n);

    string target;
    if (userFunctions.count(q.arg1)) {
        target = funcLabel(q.arg1);
    } else if (!runtimeName(q.arg1).empty()) {
        target = runtimeName(q.arg1);
        runtimeUsed.insert(target);
    } else {
        errors.push_back("function '" + q.arg1 + "' is called but never defined");
        return;
    }

    // argument block
    vector<int> offs;
    int total = 0;
    for (auto& a : args) {
        total = icg::alignUp(total, slotAlign(a.second));
        offs.push_back(total);
        total += slotSize(a.second);
    }
    int block = icg::alignUp(total, 8);
    if (block) emit("addiu $sp, $sp, -" + std::to_string(block), std::to_string(n) + " argument(s)");
    for (size_t i = 0; i < args.size(); ++i) {
        Type* t = args[i].second;
        const string& x = args[i].first;
        if (clsOf(t) == BLK) {
            addressInto("$t8", x);
            emit("addiu $t7, $sp, " + std::to_string(offs[i]));
            copyBlock("$t7", "$t8", t);
            continue;
        }
        loadVal(x, t, 0);
        Mem slot{offs[i], "$sp"};
        if (clsOf(t) == W) emit("sw   $t0, " + slot.str(), "argument " + std::to_string(i + 1) + ": " + x);
        else storeMem(t, slot, 0);
    }
    emit("jal  " + target);
    if (block) emit("addiu $sp, $sp, " + std::to_string(block), "remove the arguments");
    if (!q.result.empty()) moveResult(q.result);
}

void genReturn(const ::Quad& q) {
    if (!q.arg1.empty()) {
        Type* rt = frame->ret ? frame->ret : basic(Type::INT);
        if (rt->kind == Type::REF) rt = pointerTo(rt->base);   // a reference is returned as an address
        switch (clsOf(rt)) {
            case BLK: addressInto("$v0", q.arg1); break;
            case W: loadVal(q.arg1, rt, 0); emit("move $v0, $t0", "return value"); break;
            case L: loadVal(q.arg1, rt, 0); emit("move $v0, $t0"); emit("move $v1, $t1"); break;
            case S: case D: loadVal(q.arg1, rt, 0); break;   // already in $f0
        }
    }
    emit("j    " + frame->retLabel);
}

void genPrologue() {
    label(frame->label);
    if (frame->size <= 32767) emit("addiu $sp, $sp, -" + std::to_string(frame->size), "frame: " + std::to_string(frame->size) + " bytes");
    else { emit("li   $t6, " + std::to_string(frame->size)); emit("subu $sp, $sp, $t6", "frame"); }
    emit("sw   $ra, 0($sp)", "save return address");
    emit("sw   $fp, 4($sp)", "save caller's frame pointer");
    emit("move $fp, $sp");
}

void genEpilogue() {
    label(frame->retLabel);
    emit("move $sp, $fp");
    emit("lw   $ra, 0($sp)");
    emit("lw   $fp, 4($sp)");
    if (frame->size <= 32767) emit("addiu $sp, $sp, " + std::to_string(frame->size), "pop the frame");
    else { emit("li   $t6, " + std::to_string(frame->size)); emit("addu $sp, $sp, $t6", "pop the frame"); }
    emit("jr   $ra");
}

// va_start ap, last   ->   ap = address just after the parameter `last`
void genVaStart(const ::Quad& q) {
    string last;
    for (auto& p : frame->paramOrder) if (frame->syms[p]->src == q.arg2) last = p;
    if (last.empty()) { errors.push_back("va_start: '" + q.arg2 + "' is not a parameter"); return; }
    int off = frame->size + frame->param[last] + slotSize(frame->syms[last]->type);
    emit("li   $t0, " + std::to_string(off));
    emit("addu $t0, $t0, $fp", "first variable argument");
    storeVal(q.arg1, pointerTo(basic(Type::VOID)), 0);
}

// x = va_arg ap, type   ->   x = *ap; ap += size of the slot
void genVaArg(const ::Quad& q) {
    Type* t = q.ty ? q.ty : typeOfName(q.result);
    loadVal(q.arg1, pointerTo(basic(Type::VOID)), 0);
    emit("move $t9, $t0", "ap");
    if (slotAlign(t) == 8) {
        emit("addiu $t9, $t9, 7", "8-byte slot: align ap");
        emit("li   $t6, -8");
        emit("and  $t9, $t9, $t6");
    }
    if (clsOf(t) == BLK) {
        addressInto("$t7", q.result);
        copyBlock("$t7", "$t9", t);
    } else {
        Type* slotType = clsOf(t) == W ? basic(Type::INT) : t;     // small integers were passed as words
        loadMem(slotType, {0, "$t9"}, 0);
        storeVal(q.result, typeOfName(q.result), 0);
    }
    emit("addiu $t0, $t9, " + std::to_string(slotSize(t)), "next argument");
    storeVal(q.arg1, pointerTo(basic(Type::VOID)), 0);
}

} // namespace mips
