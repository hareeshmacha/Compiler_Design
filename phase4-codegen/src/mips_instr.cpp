// Translation of each three-address instruction into MIPS.
// Every instruction is preceded by a comment with its TAC text, so the
// assembly can be read side by side with the IR file.
#include "mips.hpp"

namespace mips {

// type of an operand: its declared type, or `ctx` for a literal
static Type* operandType(const string& x, Type* ctx) {
    Type* t = typeOfName(x);
    if (!t) return ctx;
    if (t->kind == Type::REF) return pointerTo(t->base);
    if (t->kind == Type::ARRAY) return pointerTo(t->base);
    return t;
}

static string jumpLabel(int n) { return frame->label + "_L" + std::to_string(n); }

// ---- x = y
static void genCopy(const ::Quad& q) {
    Type* t = typeOfName(q.result);
    if (!t) { errors.push_back("unknown variable '" + q.result + "'"); return; }
    if (clsOf(t) == BLK) {
        addressInto("$t9", q.result);
        addressInto("$t8", q.arg1);
        copyBlock("$t9", "$t8", t);
        return;
    }
    Type* want = q.ty ? q.ty : t;
    if (want->kind == Type::REF) want = pointerTo(want->base);
    loadVal(q.arg1, want, 0);
    storeVal(q.result, want, 0);
}

// ---- x = y op z
static void genBinary(const ::Quad& q) {
    Type* r = operandType(q.result, basic(Type::INT));
    const string& op = q.op;
    bool shift = op == "<<" || op == ">>";
    switch (clsOf(r)) {
        case W: {
            loadVal(q.arg1, operandType(q.arg1, r), 0);
            loadVal(q.arg2, operandType(q.arg2, r), 1);
            bool u = r->isUnsigned || r->kind == Type::PTR;
            string a = "$t0", b = "$t2", d = "$t4";
            if (op == "+") emit("addu " + d + ", " + a + ", " + b);
            else if (op == "-") emit("subu " + d + ", " + a + ", " + b);
            else if (op == "*") emit("mul  " + d + ", " + a + ", " + b);
            else if (op == "/" || op == "%") {
                emit(string(u ? "divu " : "div  ") + a + ", " + b);
                emit(string(op == "/" ? "mflo " : "mfhi ") + d, op == "/" ? "quotient" : "remainder");
            }
            else if (op == "&") emit("and  " + d + ", " + a + ", " + b);
            else if (op == "|") emit("or   " + d + ", " + a + ", " + b);
            else if (op == "^") emit("xor  " + d + ", " + a + ", " + b);
            else if (op == "<<") emit("sllv " + d + ", " + a + ", " + b);
            else if (op == ">>") emit(string(u ? "srlv " : "srav ") + d + ", " + a + ", " + b);
            else { errors.push_back("unknown operator '" + op + "'"); return; }
            break;
        }
        case L: {
            loadVal(q.arg1, r, 0);
            loadVal(q.arg2, shift ? basic(Type::INT) : r, 1);
            if (op == "+") {
                emit("addu $t4, $t0, $t2", "low words");
                emit("sltu $t6, $t4, $t0", "carry");
                emit("addu $t5, $t1, $t3", "high words");
                emit("addu $t5, $t5, $t6");
            } else if (op == "-") {
                emit("subu $t4, $t0, $t2", "low words");
                emit("sltu $t6, $t0, $t2", "borrow");
                emit("subu $t5, $t1, $t3", "high words");
                emit("subu $t5, $t5, $t6");
            } else if (op == "&" || op == "|" || op == "^") {
                string m = op == "&" ? "and  " : op == "|" ? "or   " : "xor  ";
                emit(m + "$t4, $t0, $t2");
                emit(m + "$t5, $t1, $t3");
            } else {
                string h;
                if (op == "*") h = "rt_llmul";
                else if (op == "/") h = r->isUnsigned ? "rt_ulldiv" : "rt_lldiv";
                else if (op == "%") h = r->isUnsigned ? "rt_ullmod" : "rt_llmod";
                else if (op == "<<") h = "rt_llshl";
                else if (op == ">>") h = r->isUnsigned ? "rt_ullshr" : "rt_llshr";
                else { errors.push_back("unknown operator '" + op + "'"); return; }
                emit("move $a0, $t0");
                emit("move $a1, $t1");
                emit("move $a2, $t2");
                emit("move $a3, $t3");
                callHelper(h);
                emit("move $t4, $v0");
                emit("move $t5, $v1");
            }
            break;
        }
        case S: case D: {
            loadVal(q.arg1, r, 0);
            loadVal(q.arg2, r, 1);
            string sfx = clsOf(r) == S ? ".s " : ".d ";
            string m = op == "+" ? "add" : op == "-" ? "sub" : op == "*" ? "mul" : op == "/" ? "div" : "";
            if (m.empty()) { errors.push_back("operator '" + op + "' on floating point"); return; }
            emit(m + sfx + "$f4, $f0, $f2");
            break;
        }
        case BLK: errors.push_back("arithmetic on a struct"); return;
    }
    storeVal(q.result, r, 2);
}

// ---- x = - y,  x = ~ y
static void genUnary(const ::Quad& q) {
    Type* r = operandType(q.result, basic(Type::INT));
    loadVal(q.arg1, r, 0);
    bool neg = q.op == "uminus";
    switch (clsOf(r)) {
        case W: emit(neg ? "subu $t4, $zero, $t0" : "nor  $t4, $t0, $zero"); break;
        case L:
            if (neg) {
                emit("subu $t4, $zero, $t0", "- (64 bit)");
                emit("sltu $t6, $zero, $t0");
                emit("subu $t5, $zero, $t1");
                emit("subu $t5, $t5, $t6");
            } else {
                emit("nor  $t4, $t0, $zero");
                emit("nor  $t5, $t1, $zero");
            }
            break;
        case S: if (!neg) { errors.push_back("~ on float"); return; } emit("neg.s $f4, $f0"); break;
        case D: if (!neg) { errors.push_back("~ on double"); return; } emit("neg.d $f4, $f0"); break;
        case BLK: errors.push_back("unary operator on a struct"); return;
    }
    storeVal(q.result, r, 2);
}

// ---- x = (type) y
static void genCast(const ::Quad& q) {
    Type* to = operandType(q.result, basic(Type::INT));
    Type* from = q.ty ? q.ty : operandType(q.arg1, literalTypeOf(q.arg1));
    if (from->kind == Type::REF || from->kind == Type::ARRAY) from = pointerTo(from->base);
    loadVal(q.arg1, from, 0);
    convertSlot(from, to, 0);
    storeVal(q.result, to, 0);
}

// memory operand of a[off] (array or struct variable a, byte offset off)
static Mem elementMem(const string& base, const string& off) {
    if (isIntLiteral(off)) return memOf(base, (int)intLiteral(off), "$t9");
    loadVal(off, basic(Type::INT), 0);
    emit("move $t7, $t0", "byte offset");
    addressInto("$t9", base);
    emit("addu $t9, $t9, $t7");
    return {0, "$t9"};
}

static void genIndexLoad(const ::Quad& q) {          // x = a[i]
    Type* t = typeOfName(q.result);
    Mem m = elementMem(q.arg1, q.arg2);
    if (clsOf(t) == BLK) {
        emit("addiu $t9, " + m.reg + ", " + std::to_string(m.off));
        addressInto("$t8", q.result);
        copyBlock("$t8", "$t9", t);
        return;
    }
    if (t->kind == Type::REF) t = pointerTo(t->base);
    loadMem(t, m, 2);
    storeVal(q.result, t, 2);
}

static void genIndexStore(const ::Quad& q) {         // a[i] = x
    Type* t = q.ty;
    if (!t) { errors.push_back("internal: store without a type"); return; }
    Mem m = elementMem(q.result, q.arg2);
    if (clsOf(t) == BLK) {
        emit("addiu $t9, " + m.reg + ", " + std::to_string(m.off));
        addressInto("$t8", q.arg1);
        copyBlock("$t9", "$t8", t);
        return;
    }
    if (t->kind == Type::REF) t = pointerTo(t->base);
    loadVal(q.arg1, t, 0);
    storeMem(t, m, 0);
}

static void genDerefLoad(const ::Quad& q) {          // x = *p
    Type* t = typeOfName(q.result);
    loadVal(q.arg1, pointerTo(basic(Type::VOID)), 0);
    emit("move $t9, $t0", "pointer");
    if (clsOf(t) == BLK) {
        addressInto("$t8", q.result);
        copyBlock("$t8", "$t9", t);
        return;
    }
    if (t->kind == Type::REF) t = pointerTo(t->base);
    loadMem(t, {0, "$t9"}, 2);
    storeVal(q.result, t, 2);
}

static void genDerefStore(const ::Quad& q) {         // *p = x
    Type* t = q.ty;
    if (!t) { errors.push_back("internal: store without a type"); return; }
    loadVal(q.result, pointerTo(basic(Type::VOID)), 0);
    emit("move $t9, $t0", "pointer");
    if (clsOf(t) == BLK) {
        addressInto("$t8", q.arg1);
        copyBlock("$t9", "$t8", t);
        return;
    }
    if (t->kind == Type::REF) t = pointerTo(t->base);
    loadVal(q.arg1, t, 0);
    storeMem(t, {0, "$t9"}, 0);
}

// ---- if x relop y goto n
static void genIf(const ::Quad& q) {
    string rel = q.result;
    string target = jumpLabel(q.target);
    Type* t = q.ty;
    if (!t) t = operandType(q.arg1, operandType(q.arg2, basic(Type::INT)));
    if (t->kind == Type::REF || t->kind == Type::ARRAY) t = pointerTo(t->base);
    if (rel.empty()) { rel = "!="; }
    string y = q.arg2.empty() ? "0" : q.arg2;
    switch (clsOf(t)) {
        case W: {
            loadVal(q.arg1, t, 0);
            loadVal(y, t, 1);
            bool u = t->isUnsigned || t->kind == Type::PTR || t->kind == Type::FUNC;
            string b = rel == "==" ? "beq " : rel == "!=" ? "bne " : rel == "<" ? "blt " : rel == ">" ? "bgt "
                     : rel == "<=" ? "ble " : "bge ";
            if (u && rel != "==" && rel != "!=") { b.pop_back(); b += "u"; }
            emit(b + " $t0, $t2, " + target, u ? "unsigned compare" : "");
            break;
        }
        case L: {
            loadVal(q.arg1, t, 0);
            loadVal(y, t, 1);
            emit("move $a0, $t0");
            emit("move $a1, $t1");
            emit("move $a2, $t2");
            emit("move $a3, $t3");
            callHelper(t->isUnsigned ? "rt_ullcmp" : "rt_llcmp");    // $v0 = -1, 0 or 1
            string b = rel == "==" ? "beq " : rel == "!=" ? "bne " : rel == "<" ? "blt " : rel == ">" ? "bgt "
                     : rel == "<=" ? "ble " : "bge ";
            emit(b + " $v0, $zero, " + target);
            break;
        }
        case S: case D: {
            loadVal(q.arg1, t, 0);
            loadVal(y, t, 1);
            string sfx = clsOf(t) == S ? ".s " : ".d ";
            if (rel == "==")      { emit("c.eq" + sfx + "$f0, $f2"); emit("bc1t " + target); }
            else if (rel == "!=") { emit("c.eq" + sfx + "$f0, $f2"); emit("bc1f " + target); }
            else if (rel == "<")  { emit("c.lt" + sfx + "$f0, $f2"); emit("bc1t " + target); }
            else if (rel == "<=") { emit("c.le" + sfx + "$f0, $f2"); emit("bc1t " + target); }
            else if (rel == ">")  { emit("c.lt" + sfx + "$f2, $f0"); emit("bc1t " + target); }
            else                  { emit("c.le" + sfx + "$f2, $f0"); emit("bc1t " + target); }
            break;
        }
        case BLK: errors.push_back("comparison of structs"); break;
    }
}

// Translates one function. Long because it is a single switch over every
// kind of TAC instruction; each case calls a small gen... function above.
void translateFunction(const icg::FuncOut& f, int index) {
    (void)index;
    FrameInfo info;
    frame = &info;
    layoutFrame(f);

    std::set<int> targets;                        // instructions that are jumped to get a label
    for (auto& q : f.code.code) if ((q.op == "goto" || q.op == "if") && q.target > 0) targets.insert(q.target);

    out << "\n# ================================================================\n";
    out << "# " << f.title << "\n";
    out << "#   frame " << frame->size << " bytes: $ra at 0($fp), old $fp at 4($fp)\n";
    for (auto& p : frame->paramOrder) out << "#   param  " << p << " at " << frame->size + frame->param[p] << "($fp)\n";
    for (auto& s : f.syms)
        if (s.kind != "param") out << "#   " << (s.kind == "temp" ? "temp   " : "local  ") << s.ir << " at " << frame->local[s.ir] << "($fp)\n";
    out << "# ================================================================\n";
    genPrologue();

    const auto& code = f.code.code;
    for (size_t i = 0; i < code.size(); ++i) {
        const ::Quad& q = code[i];
        int n = (int)i + 1;
        if (targets.count(n)) label(jumpLabel(n));
        out << "\t\t\t\t\t# " << n << ": " << q.text() << "\n";
        const string& op = q.op;
        if (op == "=") genCopy(q);
        else if (op == "uminus" || op == "~") genUnary(q);
        else if (op == "cast") genCast(q);
        else if (op == "addr") { addressInto("$t0", q.arg1); storeVal(q.result, typeOfName(q.result), 0); }
        else if (op == "load") genDerefLoad(q);
        else if (op == "store") genDerefStore(q);
        else if (op == "iload") genIndexLoad(q);
        else if (op == "istore") genIndexStore(q);
        else if (op == "goto") emit("j    " + jumpLabel(q.target));
        else if (op == "if") genIf(q);
        else if (op == "param") genParam(q);
        else if (op == "call") genCall(q);
        else if (op == "return") {
            if (i + 1 == code.size() && q.arg1.empty()) continue;      // falls into the epilogue
            genReturn(q);
        }
        else if (op == "vastart") genVaStart(q);
        else if (op == "vaarg") genVaArg(q);
        else if (op == "vaend" || op == "nop") {}
        else genBinary(q);
    }
    if (targets.count((int)code.size() + 1)) label(jumpLabel((int)code.size() + 1));
    genEpilogue();
    frame = nullptr;
}

} // namespace mips
