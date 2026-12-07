// Functions, printing the IR file, and the generator entry point.
#include "gen.hpp"
#include "icg.hpp"
#include <iostream>
#include <iomanip>

namespace icg {

// Generates one function (more than 30 lines): builds its signature and IR
// name (Class.method, overloads), declares the parameters (and `this`),
// runs a constructor's initializer list, translates the body, patches the
// goto targets and makes sure the code ends with a return.
void genFunction(const PendingBody& pb) {
    string cls = pb.cls, name, irName;
    Type* ret = basic(Type::VOID);
    vector<std::pair<string, Type*>> params;
    bool variadic = false;

    if (!pb.special.empty()) {                         // constructor / destructor
        name = pb.special;
        if (pb.ctorParams)
            for (Node* p : pb.ctorParams->kids) params.push_back({p->kids[1]->val, paramType(p)});
    } else {
        Node* dcl = pb.dcl;
        name = dcl->val;
        size_t sc = name.find("::");
        if (sc != string::npos) { cls = name.substr(0, sc); name = name.substr(sc + 2); }
        Type* t = applyDeclarator(typeFromSpec(pb.spec), dcl);
        if (t->kind != Type::FUNC) { error(dcl, "'" + name + "' is not a function"); return; }
        ret = t->base;
        variadic = t->variadic;
        Node* fn = fnSuffix(dcl);
        for (size_t i = 0; i < t->params.size(); ++i) params.push_back({fn->kids[i]->kids[1]->val, t->params[i]});
    }
    irName = cls.empty() ? name : cls + "." + name;
    {   // an overloaded function: use the IR name of the matching signature
        string key = pb.special.empty() ? (cls.empty() ? name : cls + "::" + name) : "";
        if (!key.empty() && overloadSets.count(key) && overloadSets[key].size() > 1) {
            FuncInfo me;
            for (auto& p : params) me.params.push_back(p.second);
            me.variadic = variadic;
            for (auto& o : overloadSets[key]) if (sameParams(o, me)) irName = o.ir;
        }
    }
    if (!cls.empty() && !g_records.count(cls)) { error(pb.body, "unknown class '" + cls + "'"); return; }

    outputs.emplace_back();
    F = &outputs.back();
    Q = &F->code;
    tempCount = 0; frameOffset = 0;
    irNames.clear(); labels.clear(); gotos.clear();
    curFunc = irName;                                  // statics become <irName>.<name>
    curClass = cls;

    curRet = ret;

    // signature line
    string sig = ret->str() + " " + irName + "(";
    bool hasThis = !cls.empty();
    if (hasThis) sig += pointerTo(recordType(cls))->str() + " this";
    for (size_t i = 0; i < params.size(); ++i)
        sig += ((i || hasThis) ? ", " : "") + params[i].second->str() + " " + params[i].first;
    if (variadic) sig += ", ...";
    F->title = sig + ")";
    F->name = irName; F->ret = ret; F->variadic = variadic;

    scopes.emplace_back();
    if (hasThis) declareLocal("this", pointerTo(recordType(cls)), "param");
    for (auto& p : params) if (!p.first.empty()) declareLocal(p.first, p.second, "param");

    if (name == "main" && cls.empty())                 // global objects are constructed before main's own code
        for (auto& g : globals)
            if (g.kind == "global" && needsConstruction(g.type)) constructIfNeeded(makeVar(g.ir, g.type), g.type, nullptr, pb.body);

    vector<int> next = genBlock(pb.body, true);
    scopes.pop_back();

    for (auto& g : gotos) {
        if (!labels.count(g.label)) error(g.where, "label '" + g.label + "' used but not defined in " + irName);
        else Q->at(g.instr).target = labels[g.label];
    }
    // jumps to the end of the function land on a final return
    int end = Q->nextInstr();
    bool needReturn = Q->code.empty() || Q->code.back().op != "return" || !next.empty();
    for (auto& q : Q->code) if (q.target == end) needReturn = true;
    if (needReturn) {
        Q->backpatch(next, end);
        Q->emit("return", (name == "main" && cls.empty()) ? "0" : "");
        typed(ret);
    }
    F->frame = alignUp(frameOffset, 4);
    curClass.clear();
}

// ---------------------------------------------------------------- output

string pad(const string& s, size_t w) { return s.size() >= w ? s + " " : s + string(w - s.size(), ' '); }

// Writes the IR file (more than 30 lines): record layouts, the global and
// static data, then every function with its symbol table and code.
void printProgram(std::ostream& out, const string& source) {
    out << "# Three Address Code generated from " << source << "\n";
    out << "# Each function lists its symbol table (offsets in bytes from the frame base),\n";
    out << "# then its numbered instructions. Jump targets are instruction numbers.\n\n";

    bool anyRecord = false;
    for (auto& [name, r] : g_records) if (r.complete && !r.fields.empty()) anyRecord = true;
    if (anyRecord) {
        out << "=== RECORD LAYOUTS ===\n";
        for (auto& [name, r] : g_records) {
            if (!r.complete) continue;
            string shown = name.rfind("__anon", 0) == 0 ? "<anonymous>" : name;
            out << r.kind << " " << shown << "   (size " << r.size << ", align " << r.align << ")\n";
            for (auto& f : r.fields)
                out << "    " << pad(f.name, 14) << pad(f.type->str(), 22) << "offset " << std::setw(3) << f.offset
                    << (r.kind == "class" ? "   " + f.access : "") << "\n";
            for (auto& m : r.methods) out << "    method " << name << "." << m << "\n";
            for (auto& c : r.ctors) out << "    constructor " << c << "\n";
        }
        out << "\n";
    }

    if (!globals.empty()) {
        out << "=== GLOBAL / STATIC DATA ===\n";
        out << "    " << pad("name", 18) << pad("kind", 8) << pad("type", 22) << pad("width", 7) << "initial value\n";
        for (auto& g : globals)
            out << "    " << pad(g.ir, 18) << pad(g.kind, 8) << pad(g.type->str(), 22)
                << pad(std::to_string(sizeOf(g.type)), 7) << g.init << "\n";
        out << "\n";
    }

    for (auto& f : outputs) {
        out << "=== FUNCTION " << f.title << " ===\n";
        out << "  symbol table:\n";
        out << "    " << pad("name", 14) << pad("kind", 7) << pad("type", 22) << pad("width", 7) << "offset\n";
        for (auto& s : f.syms)
            out << "    " << pad(s.ir, 14) << pad(s.kind, 7) << pad(s.type->str(), 22)
                << pad(std::to_string(sizeOf(s.type)), 7) << s.offset << "\n";
        out << "    frame size: " << f.frame << " bytes\n";
        out << "  code:\n";
        f.code.print(out);
        out << "\n";
    }
}

} // namespace icg

using namespace icg;

// Entry point of Phase 3 (more than 30 lines). Pass 1 records types,
// globals and every function signature; pass 2 generates the function
// bodies. Returns false, after printing the errors, if any were found.
bool generateIR(Node* program, const string& sourceName, std::ostream& out) {
    scopes.clear();
    scopes.emplace_back();

    // Pass 1: types, globals and function signatures, in source order.
    for (Node* d : program->kids) {
        if (!d) continue;
        if (d->kind == "decl") genGlobalDecl(d);
        else if (d->kind == "func") {
            Node* dcl = d->kids[1];
            Type* t = applyDeclarator(typeFromSpec(d->kids[0]), dcl);
            if (t->kind != Type::FUNC) { error(dcl, "bad function definition"); continue; }
            string name = dcl->val;
            size_t sc = name.find("::");
            FuncInfo fi;
            fi.ir = sc == string::npos ? name : name.substr(0, sc) + "." + name.substr(sc + 2);
            fi.ret = t->base; fi.params = t->params; fi.variadic = t->variadic; fi.isMethod = sc != string::npos;
            if (sc != string::npos) {
                string cls = name.substr(0, sc);
                if (g_records.count(cls)) g_records[cls].methods.push_back(name.substr(sc + 2));
            }
            registerFunction(name, fi);
            pending.push_back({d->kids[0], dcl, d->kids[2], "", "", nullptr});
        }
    }

    // Pass 2: function bodies (all signatures are known by now).
    for (size_t i = 0; i < pending.size(); ++i) genFunction(pending[i]);

    if (!errors.empty()) {
        for (auto& e : errors) std::cerr << "IR error: " << e << "\n";
        return false;
    }
    printProgram(out, sourceName);
    return true;
}
