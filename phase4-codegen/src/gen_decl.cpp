// Declarations: locals, globals, statics, typedefs and initializers.
#include "gen.hpp"
#include <algorithm>

namespace icg {

// runs the constructor whose parameter count matches the arguments
void callConstructor(const Val& self, const Record* r, const vector<Node*>& argNodes, Node* where) {
    string key = r->name + "::" + r->name + "/" + std::to_string(argNodes.size());
    if (!funcs.count(key)) {
        if (!argNodes.empty() || r->hasCtor)
            error(where, "no constructor of " + r->name + " takes " + std::to_string(argNodes.size()) + " argument(s)");
        return;
    }
    FuncInfo& f = funcs[key];
    vector<Val> args;
    for (size_t i = 0; i < argNodes.size(); ++i) {
        Type* pt = f.params[i];
        if (pt->kind == Type::REF) args.push_back(addressOf(genLValue(argNodes[i])));
        else args.push_back(convert(genExpr(argNodes[i]), pt));
    }
    Q->emit("param", self.place); typed(self.type);
    for (auto& a : args) { Q->emit("param", a.place); typed(a.type); }
    Q->emit("call", f.ir, std::to_string(args.size() + 1));
}

// true when an object of type t needs a constructor call: a class with a
// constructor, a record with such a member, or an array of either
bool needsConstruction(Type* t) {
    while (t->kind == Type::ARRAY) t = t->base;
    const Record* r = recordOf(t);
    if (!r) return false;
    if (r->hasCtor) return true;
    for (auto& f : r->fields) if (needsConstruction(f.type)) return true;
    return false;
}

void constructIfNeeded(const LValue& obj, Type* t, Node* ctorArgs, Node* where) {
    if (t->kind == Type::ARRAY) {                         // Counter arr[3]: construct every element
        int w = sizeOf(t->base);
        for (int i = 0; i < t->length; ++i) constructIfNeeded(withOffset(obj, std::to_string(i * w), t->base), t->base, nullptr, where);
        return;
    }
    const Record* r = recordOf(t);
    if (!r) {
        if (ctorArgs) error(ctorArgs, "only class objects can be initialized with ( )");
        return;
    }
    if (r->kind != "union")
    for (auto& f : r->fields)                             // member objects are built first, as in C++
        if (needsConstruction(f.type)) constructIfNeeded(withOffset(obj, std::to_string(f.offset), f.type), f.type, nullptr, where);
    if (!r->hasCtor && !ctorArgs) return;
    vector<Node*> args;
    if (ctorArgs) args = ctorArgs->kids[0]->kids;
    callConstructor(addressOf(obj), r, args, ctorArgs ? ctorArgs : where);
}

// typedef struct { ... } Name;  -> the anonymous record takes the typedef's name
Type* nameAnonymous(Type* t, const string& name) {
    if (t->kind == Type::RECORD && t->tag.rfind("__anon", 0) == 0 && !g_records.count(name)) {
        Record r = g_records[t->tag];
        g_records.erase(t->tag);
        r.name = name;
        g_records[name] = r;
        t->tag = name;
    }
    return t;
}

// Declaration inside a function (more than 30 lines): for every declarator
// works out its type, then handles typedef, local prototypes, static locals
// (moved to the data section), references (bound to an address), and normal
// locals with an initializer or a constructor call.
void genLocalDecl(Node* decl) {
    Node* spec = decl->kids[0];
    Type* base = typeFromSpec(spec);
    if (!decl->kid(1)) return;
    bool isStatic = specHas(spec, "static");
    bool isTypedef = specHas(spec, "typedef");
    bool isConstSpec = specHas(spec, "const");
    for (Node* init : decl->kid(1)->kids) {
        Node* dcl = init->kids[0];
        Node* value = init->kid(1);
        bool isConst = isConstSpec && dcl->kids[0]->val.empty();   // const int k; not const int *p
        if (isTypedef) { typedefs[dcl->val] = nameAnonymous(applyDeclarator(base, dcl), dcl->val); continue; }
        Type* t;
        if (!base) {                                       // auto x = expr;
            t = applyDeclarator(value ? peekType(value) : basic(Type::INT), dcl);
        } else {
            t = completeArray(applyDeclarator(base, dcl), value);
        }
        if (t->kind == Type::FUNC) {                        // local prototype
            FuncInfo fi; fi.ir = dcl->val; fi.ret = t->base; fi.params = t->params; fi.variadic = t->variadic;
            registerFunction(dcl->val, fi);
            continue;
        }
        if (isStatic && scopes.back().count(dcl->val)) error(dcl, "redeclaration of '" + dcl->val + "' in the same scope");
        if (isStatic) {                                     // lives in static storage, initialized once
            // f.k; a second static k in the same function (another block) becomes f.k.1
            string ir = curFunc + "." + dcl->val;
            for (int n = 1; std::any_of(globals.begin(), globals.end(), [&](const Sym& g) { return g.ir == ir; }); ++n)
                ir = curFunc + "." + dcl->val + "." + std::to_string(n);
            Sym s; s.src = dcl->val; s.ir = ir; s.kind = "static"; s.type = t; s.isConst = isConst;
            s.init = value ? initText(value, t, value) : "0";
            if (value) s.data = initData(value, t, value);
            globals.push_back(s);
            scopes.back()[dcl->val] = s;
            continue;
        }
        if (t->kind == Type::REF) {
            Sym& s = declareLocal(dcl->val, t, "local", dcl);
            if (!value) { error(dcl, "reference '" + dcl->val + "' must be initialized"); continue; }
            Val a = bindReference(t, value);                // const int &r = 5 uses a temporary
            Q->emit("=", a.place, "", s.ir);
            continue;
        }
        Sym& s = declareLocal(dcl->val, t, "local", dcl);
        s.isConst = isConst;
        LValue lv = makeVar(s.ir, t);
        Node* ctorArgs = nullptr;
        for (Node* k : dcl->kids) if (k->kind == "ctorargs") ctorArgs = k;
        if (value) initialize(lv, t, value);
        else constructIfNeeded(lv, t, ctorArgs, dcl);
    }
}

// Declaration at file level (more than 30 lines): typedefs, function
// prototypes and global variables with their constant initial values. A
// repeated declaration (int x; ... int x = 5;) refers to the same variable.
void genGlobalDecl(Node* decl) {
    Node* spec = decl->kids[0];
    Type* base = typeFromSpec(spec);
    if (!decl->kid(1)) return;
    bool isTypedef = specHas(spec, "typedef");
    for (Node* init : decl->kid(1)->kids) {
        Node* dcl = init->kids[0];
        Node* value = init->kid(1);
        if (isTypedef) { typedefs[dcl->val] = nameAnonymous(applyDeclarator(base, dcl), dcl->val); continue; }
        if (!base) { error(dcl, "'auto' is only supported for local variables"); continue; }
        Type* t = completeArray(applyDeclarator(base, dcl), value);
        if (t->kind == Type::FUNC) {
            string name = dcl->val;
            if (name.find("::") == string::npos) {
                FuncInfo fi; fi.ir = name; fi.ret = t->base; fi.params = t->params; fi.variadic = t->variadic;
                registerFunction(name, fi);
            }
            continue;
        }
        if (dcl->val.find("::") != string::npos) {         // int Counter::count = 5;
            error(dcl, "static class members are not supported by this compiler");
            continue;
        }
        auto prev = std::find_if(globals.begin(), globals.end(), [&](const Sym& g) { return g.ir == dcl->val && g.kind == "global"; });
        if (prev != globals.end()) {                       // int x;  ...  int x = 5;  is one variable
            if (value && !prev->data.empty()) { error(dcl, "redefinition of '" + dcl->val + "'"); continue; }
            if (prev->type->str() != t->str() && prev->type->kind != Type::ARRAY) { error(dcl, "conflicting types for '" + dcl->val + "'"); continue; }
            if (value) { prev->init = initText(value, t, value); prev->data = initData(value, t, value); prev->type = t; }
            scopes[0][dcl->val] = *prev;
            continue;
        }
        Sym s; s.src = dcl->val; s.ir = dcl->val; s.kind = "global"; s.type = t;
        s.isConst = specHas(spec, "const") && dcl->kids[0]->val.empty();
        s.init = value ? initText(value, t, value) : "0";
        if (value) s.data = initData(value, t, value);
        globals.push_back(s);
        scopes[0][dcl->val] = s;
    }
}

} // namespace icg
