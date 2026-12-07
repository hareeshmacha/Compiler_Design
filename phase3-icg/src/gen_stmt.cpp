// Statements, translated with backpatching (Dragon Book 6.6 - 6.7).
// Each statement returns its next list.
#include "gen.hpp"

namespace icg {

vector<int> genBlock(Node* block, bool newScope) {
    if (newScope) scopes.emplace_back();
    vector<int> next;
    for (Node* st : block->kids) {
        Q->backpatch(next, Q->nextInstr());
        next = genStmt(st);
    }
    if (newScope) scopes.pop_back();
    return next;
}

JumpCtx* nearestLoop() {
    for (auto it = jumpStack.rbegin(); it != jumpStack.rend(); ++it) if (!it->isSwitch) return &*it;
    return nullptr;
}

// Translates one statement with backpatching and returns its next list
// (more than 30 lines: one case per statement - if, if-else, while, until,
// do-while, for, switch / case / default, break, continue, return, goto,
// labels, declarations and expression statements).
vector<int> genStmt(Node* s) {
    const string& k = s->kind;
    vector<int> none;
    if (k == "block") return genBlock(s);
    if (k == "empty") return none;
    if (k == "exprstmt") {
        Node* e = s->kids[0];                       // x++; as a statement needs no copy of the old value
        if (e->kind == "postinc") e->kind = "preinc";
        else if (e->kind == "postdec") e->kind = "predec";
        genExpr(e);
        return none;
    }
    if (k == "decl") { genLocalDecl(s); return none; }

    if (k == "if") {                        // S -> if (B) S1
        BoolCode b = genCond(s->kids[0]);
        Q->backpatch(b.truelist, Q->nextInstr());
        vector<int> n1 = genStmt(s->kids[1]);
        return QuadList::merge(b.falselist, n1);
    }
    if (k == "ifelse") {                    // S -> if (B) S1 N else S2
        BoolCode b = genCond(s->kids[0]);
        Q->backpatch(b.truelist, Q->nextInstr());
        vector<int> n1 = genStmt(s->kids[1]);
        int skip = Q->emitJump("goto");
        Q->backpatch(b.falselist, Q->nextInstr());
        vector<int> n2 = genStmt(s->kids[2]);
        return QuadList::merge(QuadList::merge(n1, {skip}), n2);
    }
    if (k == "while" || k == "until") {     // until (B) S == while (!B) S
        int begin = Q->nextInstr();
        BoolCode b = genCond(s->kids[0]);
        vector<int> enter = (k == "while") ? b.truelist : b.falselist;
        vector<int> leave = (k == "while") ? b.falselist : b.truelist;
        Q->backpatch(enter, Q->nextInstr());
        jumpStack.push_back({false, {}, {}});
        vector<int> n1 = genStmt(s->kids[1]);
        Q->backpatch(n1, begin);
        int back = Q->emitJump("goto");
        Q->at(back).target = begin;
        JumpCtx ctx = jumpStack.back(); jumpStack.pop_back();
        Q->backpatch(ctx.conts, begin);
        return QuadList::merge(leave, ctx.breaks);
    }
    if (k == "dowhile") {                   // S -> do S1 while (B);
        int begin = Q->nextInstr();
        jumpStack.push_back({false, {}, {}});
        vector<int> n1 = genStmt(s->kids[0]);
        JumpCtx ctx = jumpStack.back(); jumpStack.pop_back();
        int test = Q->nextInstr();
        Q->backpatch(n1, test);
        Q->backpatch(ctx.conts, test);
        BoolCode b = genCond(s->kids[1]);
        Q->backpatch(b.truelist, begin);
        return QuadList::merge(b.falselist, ctx.breaks);
    }
    if (k == "for") {                       // for (init; B; step) S
        scopes.emplace_back();
        genStmt(s->kids[0]);
        int begin = Q->nextInstr();
        BoolCode b;
        Node* cond = s->kids[1];
        if (cond->kind == "exprstmt") {
            b = genCond(cond->kids[0]);
            Q->backpatch(b.truelist, Q->nextInstr());
        }
        jumpStack.push_back({false, {}, {}});
        vector<int> n1 = genStmt(s->kids[3]);
        JumpCtx ctx = jumpStack.back(); jumpStack.pop_back();
        int stepStart = Q->nextInstr();
        Q->backpatch(n1, stepStart);
        Q->backpatch(ctx.conts, stepStart);
        if (s->kids[2]->kind != "empty") {
            Node* step = s->kids[2];
            if (step->kind == "postinc") step->kind = "preinc";
            else if (step->kind == "postdec") step->kind = "predec";
            genExpr(step);
        }
        int back = Q->emitJump("goto");
        Q->at(back).target = begin;
        scopes.pop_back();
        return QuadList::merge(b.falselist, ctx.breaks);
    }
    if (k == "switch") {                    // tests are placed after the body (Dragon Book 6.8)
        Val v = convert(genExpr(s->kids[0]), basic(Type::INT));
        string t = newTemp(basic(Type::INT));
        Q->emit("=", v.place, "", t);
        int toTests = Q->emitJump("goto");
        jumpStack.push_back({true, {}, {}});
        switchStack.emplace_back();
        vector<int> n = genStmt(s->kids[1]);
        int pastTests = Q->emitJump("goto");
        JumpCtx ctx = jumpStack.back(); jumpStack.pop_back();
        SwitchCtx sw = switchStack.back(); switchStack.pop_back();
        Q->at(toTests).target = Q->nextInstr();
        for (auto& c : sw.cases) {
            int j = Q->emitJump("if", t, c.first, "==");
            typed(basic(Type::INT));
            Q->at(j).target = c.second;
        }
        vector<int> exits = QuadList::merge(QuadList::merge(n, {pastTests}), ctx.breaks);
        int last = Q->emitJump("goto");
        if (sw.deflt > 0) Q->at(last).target = sw.deflt;
        else exits.push_back(last);
        return exits;
    }
    if (k == "case" || k == "default") {
        if (switchStack.empty()) { error(s, "'" + k + "' outside a switch"); return genStmt(s->kids.back()); }
        if (k == "case") {
            bool ok = true;
            long long v = evalConst(s->kids[0], ok);
            if (!ok) error(s, "case label must be a constant");
            for (auto& c : switchStack.back().cases)
                if (c.first == std::to_string(v)) error(s, "duplicate case value " + std::to_string(v));
            switchStack.back().cases.push_back({std::to_string(v), Q->nextInstr()});
        } else {
            if (switchStack.back().deflt > 0) error(s, "multiple default labels in one switch");
            switchStack.back().deflt = Q->nextInstr();
        }
        return genStmt(s->kids.back());
    }
    if (k == "break") {
        if (jumpStack.empty()) { error(s, "'break' outside a loop or switch"); return none; }
        jumpStack.back().breaks.push_back(Q->emitJump("goto"));
        return none;
    }
    if (k == "continue") {
        JumpCtx* loop = nearestLoop();
        if (!loop) { error(s, "'continue' outside a loop"); return none; }
        loop->conts.push_back(Q->emitJump("goto"));
        return none;
    }
    if (k == "return") {
        if (s->kids.empty()) {
            if (curRet && curRet->kind != Type::VOID) error(s, "'return' with no value in a function returning " + curRet->str());
            Q->emit("return");
            return none;
        }
        if (curRet && curRet->kind == Type::REF) {               // int &f(...) { return a[i]; }
            Val addr = addressOfExpr(s->kids[0], false);
            Q->emit("return", addr.place);
            typed(addr.type);
            return none;
        }
        Val v = genExpr(s->kids[0]);
        if (curRet && curRet->kind == Type::VOID) error(s, "returning a value from a void function");
        else { checkAssignable(curRet, v, s, "invalid return value"); v = convert(v, curRet); }
        Q->emit("return", v.place);
        typed(v.type);
        return none;
    }
    if (k == "goto") {
        gotos.push_back({s->val, Q->emitJump("goto"), s});
        return none;
    }
    if (k == "label") {
        if (labels.count(s->val)) error(s, "label '" + s->val + "' defined twice");
        labels[s->val] = Q->nextInstr();
        return genStmt(s->kids[0]);
    }
    error(s, "cannot translate statement '" + k + "'");
    return none;
}

} // namespace icg
