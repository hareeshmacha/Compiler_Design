#ifndef MIPS_HPP
#define MIPS_HPP

// Phase 4: MIPS code generation (for the MARS 4.5 simulator).
//
// Input : the three-address code of Phase 3, still in memory (icg::outputs,
//         icg::globals), with the symbol table of every function.
// Output: one .asm file = data section + startup code + every function +
//         the run-time library routines the program uses.
//
// The translation is deliberately simple: every variable and temporary has
// a fixed place in memory (its slot in the stack frame, or a label in the
// data section). Each TAC instruction loads its operands into registers,
// does the operation and stores the result back:
//
//     t3 = a + b      ->      lw   $t0, 8($fp)      # a
//                             lw   $t2, 12($fp)     # b
//                             addu $t4, $t0, $t2
//                             sw   $t4, 20($fp)     # t3
//
// The code is split by job:
//   mips_frame.cpp    stack frames, where every name lives, loads and stores
//   mips_data.cpp     data section: globals, statics, strings, float constants
//   mips_instr.cpp    translation of each TAC instruction
//   mips_call.cpp     param / call / return / va_arg (the calling convention)
//   mips_runtime.cpp  run-time library written in MIPS (printf, malloc, ...)
//   mips_gen.cpp      generateMIPS(): puts the whole program together

#include <string>
#include <vector>
#include <map>
#include <set>
#include <sstream>
#include "gen.hpp"

namespace mips {

using std::string;
using std::vector;

// The class of a value decides which registers and instructions are used.
enum Cls {
    W,      // 1, 2 or 4 byte integer, bool, pointer, reference  -> one integer register
    L,      // long long (64 bit)                                -> two integer registers (lo, hi)
    S,      // float                                             -> one FPU register
    D,      // double                                            -> FPU register pair
    BLK     // struct / union / class / array                    -> copied byte by byte (or word by word)
};

// A memory operand "off(reg)".
struct Mem {
    int off;
    string reg;
    string str(int extra = 0) const { return std::to_string(off + extra) + "(" + reg + ")"; }
};

// Value registers. Slot 0 and 1 hold the operands, slot 2 the result.
//   slot     W      L (lo, hi)     S / D
//    0      $t0    $t0, $t1        $f0
//    1      $t2    $t2, $t3        $f2
//    2      $t4    $t4, $t5        $f4
// $t7, $t8, $t9 hold addresses; $t6 is a scratch register.
string wreg(int slot);
string hreg(int slot);       // high word of a long long
string freg(int slot);

// ---- mips_frame.cpp: where things live
struct FrameInfo {
    string label;                         // f_main
    string retLabel;                      // f_main_ret
    int size = 0;                         // bytes below the arguments: locals, temps, $ra, $fp
    std::map<string, int> local;          // locals and temps: offset from $fp
    std::map<string, int> param;          // parameters: offset in the argument block
    std::map<string, const icg::Sym*> syms;
    vector<string> paramOrder;
    Type* ret = nullptr;
};

extern std::ostringstream out;            // .text of the program
extern FrameInfo* frame;                  // function being translated
extern std::map<string, const icg::Sym*> globalSyms;
extern std::set<string> userFunctions;    // IR names of functions with a body
extern std::set<string> runtimeUsed;      // run-time routines needed by the program
extern vector<string> errors;

void emit(const string& instr, const string& comment = "");
void label(const string& name);
string newLabel();
string mangle(const string& irName);      // Point.move -> Point__move
string funcLabel(const string& irName);   // f_main
string globalLabel(const string& irName); // g_counter__calls

Cls clsOf(Type* t);
int slotSize(Type* t);                    // size of an argument slot: 4, 8 or the struct size
int slotAlign(Type* t);

bool isSymbol(const string& name);
Type* typeOfName(const string& name);     // type of a variable or temporary (nullptr if not one)
bool isIntLiteral(const string& s);
bool isFloatLiteral(const string& s);
long long intLiteral(const string& s);    // 5, -3, 'a', '\n'
Type* literalTypeOf(const string& s);

void layoutFrame(const icg::FuncOut& f);
Mem memOf(const string& name, int extra, const string& scratch);   // memory operand of a variable
void addressInto(const string& reg, const string& name);           // reg = &name

void loadMem(Type* t, const Mem& m, int slot);     // slot registers = value of type t at m
void storeMem(Type* t, const Mem& m, int slot);    // value at m = slot registers
void loadVal(const string& operand, Type* want, int slot);   // operand (name or literal) as type want
void storeVal(const string& name, Type* t, int slot);
void convertSlot(Type* from, Type* to, int slot);  // (to) value, in place
void copyBlock(const string& dst, const string& src, Type* t);   // *dst = *src, sizeof(t) bytes
void callHelper(const string& routine);            // jal to a run-time helper, recorded as used

// ---- mips_data.cpp
string stringLabel(const string& literal);         // "abc" -> str_3
string floatLabel(double v, bool isDouble);        // 2.5 -> dbl_1
void emitData(std::ostream& o);

// ---- mips_instr.cpp
void translateFunction(const icg::FuncOut& f, int index);

// ---- mips_call.cpp
void genParam(const ::Quad& q);
void genCall(const ::Quad& q);
void genReturn(const ::Quad& q);
void genVaStart(const ::Quad& q);
void genVaArg(const ::Quad& q);
void genPrologue();
void genEpilogue();
string runtimeName(const string& libFunction);     // printf -> rt_printf, "" if none

// ---- mips_runtime.cpp
void emitRuntime(std::ostream& o);

// ---- mips_gen.cpp
bool generateMIPS(const string& sourceName, std::ostream& o, bool optimize);

} // namespace mips

#endif
