#ifndef GEN_HPP
#define GEN_HPP

// Shared declarations of the intermediate code generator. The generator is
// split by job:
//   gen_symbols.cpp  state, scopes, temporaries, error reporting
//   gen_types.cpp    types, declarators, struct / union / class layouts, constants
//   gen_lvalue.cpp   conversions, arithmetic, addressing (arrays, fields, pointers)
//   gen_expr.cpp     expressions, calls and boolean expressions (jumps)
//   gen_decl.cpp     declarations
//   gen_init.cpp     initializers: positional, designated, brace elision
//   gen_stmt.cpp     statements (backpatching)
//   gen_func.cpp     functions, printing the IR, generateIR()

#include <string>
#include <vector>
#include <map>
#include <ostream>
#include "ast.hpp"
#include "tac.hpp"
#include "types.hpp"

namespace icg {

using std::string;
using std::vector;

struct DataItem {        // one scalar of a global's initial value
    int offset;          // byte offset inside the variable
    Type* type;          // type stored there
    string text;         // 5, 2.5, 'a', "text" (address of a string), &x, a function name
};

struct Sym {
    string src;          // name in the source
    string ir;           // name used in the IR (renamed when shadowing)
    string kind;         // global, static, param, local, temp
    Type* type;
    int offset = 0;
    string init;         // globals: initial value, as printed in the IR
    vector<DataItem> data;   // globals: the same value, scalar by scalar (empty = all zero)
    bool isConst = false;  // declared const (not a pointer to const)
};

struct FuncInfo {
    string ir;           // IR name: f, Class.method, or f_id when f is overloaded
    string baseIr;       // IR name before overloading suffixes
    Type* ret;
    vector<Type*> params;
    bool variadic = false;
    bool isMethod = false;
};

struct Val {             // result of an expression
    string place;
    Type* type;
    bool isConst = false;
    long long value = 0;
};

struct LValue {          // something that can be assigned
    enum Kind { VAR, INDEXED, DEREF } kind;
    string base;         // VAR: name; INDEXED: array/record name; DEREF: pointer place
    string offset;       // INDEXED: byte offset (constant or temporary)
    Type* type;
};

struct BoolCode { vector<int> truelist, falselist; };

struct FuncOut {         // generated function, printed at the end
    string title;
    string name;         // IR name (f, Class.method, f_i for overloads)
    Type* ret = nullptr; // return type
    bool variadic = false;
    vector<Sym> syms;
    QuadList code;
    int frame = 0;
};

struct PendingBody {     // function bodies are generated after all declarations
    Node* spec; Node* dcl; Node* body; string cls; string special; Node* ctorParams;
};

struct GotoRef { string label; int instr; Node* where; };
struct JumpCtx { bool isSwitch; vector<int> breaks, conts; };
struct SwitchCtx { vector<std::pair<string, int>> cases; int deflt = -1; };

// ---- generator state (gen_symbols.cpp)
extern vector<string> errors;
extern std::map<string, Type*> typedefs;
extern std::map<string, long long> enumConsts;
extern std::map<string, FuncInfo> funcs;
extern std::map<string, vector<FuncInfo>> overloadSets;   // every signature of each function name
extern vector<Sym> globals;
extern vector<std::map<string, Sym>> scopes;
extern vector<FuncOut> outputs;
extern vector<PendingBody> pending;
extern QuadList* Q;
extern FuncOut* F;
extern int tempCount;
extern int frameOffset;
extern string curFunc, curClass;
extern Type* curRet;
extern std::map<string, int> irNames;
extern std::map<string, int> labels;
extern vector<GotoRef> gotos;
extern vector<JumpCtx> jumpStack;
extern vector<SwitchCtx> switchStack;

// ---- gen_symbols.cpp
void error(Node* n, const string& msg);
bool isNumber(const string& s);
Val constant(long long v, Type* t = nullptr);
const Sym* lookup(const string& name);
int alignUp(int x, int a);
Sym& declareLocal(const string& src, Type* t, const string& kind, Node* where = nullptr);
string newTemp(Type* t);
void typed(Type* t);          // records the type of the last emitted instruction
long long eval(const string& op, long long a, long long b, Type* t, bool& ok);   // constant folding

// ---- gen_types.cpp
int charValue(const string& lit);
vector<string> stringChars(const string& lit);
long long parseInt(const string& text);
Type* literalType(const string& text);
Type* typeFromName(const string& v, Node* where);
Type* typeFromSpec(Node* spec);
bool specHas(Node* spec, const string& flag);

Node* fnSuffix(Node* dcl);
Type* paramType(Node* param);
Type* applyDeclarator(Type* base, Node* dcl);
void defineEnum(Node* edef);
void defineRecord(Node* sdef);
void registerFunction(const string& key, const FuncInfo& fi);
bool sameParams(const FuncInfo& a, const FuncInfo& b);
FuncInfo* resolveCall(const string& key, const vector<Node*>& args, Node* where);
Val addressOfExpr(Node* e, bool allowTemp);
Val bindReference(Type* refType, Node* arg);
long long evalConst(Node* e, bool& ok);

// ---- gen_lvalue.cpp
string addOffsets(const string& a, const string& b, Type* resultType = nullptr);   // temp typed resultType (default int)
string scale(const Val& i, int w);
Val convert(const Val& v, Type* to, bool isExplicit = false);
Type* commonType(Type* a, Type* b);
Val arith(const string& op, Val a, Val b, Node* where);
LValue makeVar(const string& name, Type* t);
LValue withOffset(const LValue& lv, const string& off, Type* t);
Val loadValue(const LValue& lv);
void storeValue(const LValue& lv, const Val& v);
Val addressOf(const LValue& lv);
const Record* recordOf(Type* t);
bool isLValueNode(Node* e);
LValue fieldOf(const LValue& obj, const string& field, Node* where, bool viaPointer, const string& ptrPlace);
LValue genLValue(Node* e);

// ---- gen_expr.cpp
Val materialize(Node* e);
Type* typeName(Node* tn);
Val assignTo(const LValue& lv, Val v, Node* where = nullptr);
void checkAssignable(Type* to, const Val& v, Node* where, const string& what);
Val incDec(Node* e, bool inc, bool post);
void checkNotConst(Node* target, Node* where);
Val genExpr(Node* e);
Type* peekType(Node* e);
Val genCall(Node* e);
FuncInfo* libraryFunction(const string& name);
BoolCode genCond(Node* e);

// ---- gen_init.cpp
void initialize(const LValue& target, Type* t, Node* init);
Type* completeArray(Type* t, Node* init);
string initText(Node* init, Type* t, Node* where);
vector<DataItem> initData(Node* init, Type* t, Node* where);

// ---- gen_decl.cpp
void constructIfNeeded(const LValue& obj, Type* t, Node* ctorArgs = nullptr, Node* where = nullptr);
bool needsConstruction(Type* t);
void callConstructor(const Val& self, const Record* r, const vector<Node*>& argNodes, Node* where);
Type* nameAnonymous(Type* t, const string& name);
void genLocalDecl(Node* decl);
void genGlobalDecl(Node* decl);

// ---- gen_stmt.cpp
vector<int> genBlock(Node* block, bool newScope = true);
JumpCtx* nearestLoop();
vector<int> genStmt(Node* s);

// ---- gen_func.cpp
void genFunction(const PendingBody& pb);
string pad(const string& s, size_t w);
void printProgram(std::ostream& out, const string& source);

} // namespace icg

#endif
