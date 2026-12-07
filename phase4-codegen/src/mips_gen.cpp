// generateMIPS(): puts the program together.
//
//   .data      globals, statics, strings, float constants   (mips_data.cpp)
//   .text      main: startup code, calls f_main, exits with its return value
//              f_...: one block per function                (mips_instr.cpp)
//              rt_...: run-time library routines used        (mips_runtime.cpp)
#include "mips.hpp"
#include <iostream>
#include "optimize.hpp"

namespace mips {

// MARS starts at the first instruction of .text. It passes the program
// arguments ("pa a b c" on its command line) as $a0 = count, $a1 = array of
// strings. C expects argv[0] to be the program name, so a new argv is built
// with the name in front, then main(argc, argv) is called.
static void emitStartup(std::ostream& o, const string& progName) {
    o << "\t.text\n"
         "\t.globl main\n"
         "main:\t\t\t\t\t\t# program entry (startup code)\n"
         "\tli   $t6, -8\n"
         "\tand  $sp, $sp, $t6              # 8-byte aligned stack\n";
    // MARS cannot write "label+offset" in .word, so a global that starts with
    // the address of an element (int *p = &arr[2];) is filled in here
    for (auto& g : icg::globals)
        for (auto& it : g.data) {
            size_t plus = it.text.find('+');
            if (it.text.empty() || it.text[0] != '&' || plus == string::npos) continue;
            o << "\tla   $t0, " << globalLabel(it.text.substr(1, plus - 1)) << "\n"
              << "\tli   $t2, " << it.text.substr(plus + 1) << "\n"
              << "\taddu $t0, $t0, $t2                # " << g.src << " = " << it.text << "\n"
              << "\tla   $t1, " << globalLabel(g.ir) << "\n"
              << "\tsw   $t0, " << it.offset << "($t1)\n";
        }
    o <<
         "\tmove $s0, $a0                   # number of program arguments\n"
         "\tmove $s1, $a1                   # their addresses\n"
         "\taddiu $a0, $s0, 2               # argv: name, arguments, NULL\n"
         "\tsll  $a0, $a0, 2\n"
         "\tli   $v0, 9                     # sbrk\n"
         "\tsyscall\n"
         "\tmove $s2, $v0                   # new argv\n"
         "\tla   $t0, prog_name\n"
         "\tsw   $t0, 0($s2)                # argv[0] = program name\n"
         "\tmove $t1, $zero\n"
         "start_args:\n"
         "\tbeq  $t1, $s0, start_args_done\n"
         "\tsll  $t2, $t1, 2\n"
         "\taddu $t3, $s1, $t2\n"
         "\tlw   $t4, 0($t3)\n"
         "\taddu $t3, $s2, $t2\n"
         "\tsw   $t4, 4($t3)                # argv[i + 1]\n"
         "\taddiu $t1, $t1, 1\n"
         "\tj    start_args\n"
         "start_args_done:\n"
         "\tsll  $t2, $s0, 2\n"
         "\taddu $t3, $s2, $t2\n"
         "\tsw   $zero, 4($t3)              # argv[argc] = NULL\n"
         "\taddiu $s0, $s0, 1               # argc counts the name too\n"
         "\taddiu $sp, $sp, -8\n"
         "\tsw   $s0, 0($sp)                # argument 1: argc\n"
         "\tsw   $s2, 4($sp)                # argument 2: argv\n"
         "\tjal  f_main\n"
         "\taddiu $sp, $sp, 8\n"
         "\tmove $a0, $v0                   # exit code = return value of main\n"
         "\tli   $v0, 17                    # exit2\n"
         "\tsyscall\n";
    (void)progName;
}

// Entry point of Phase 4 (more than 30 lines): translates every function,
// then writes the header, the data section, the startup code, the
// functions and the run-time routines they use.
bool generateMIPS(const string& sourceName, std::ostream& o, bool optimize) {
    globalSyms.clear(); userFunctions.clear(); runtimeUsed.clear(); errors.clear();
    out.str(""); out.clear();
    for (auto& g : icg::globals) globalSyms[g.ir] = &g;
    for (auto& f : icg::outputs) userFunctions.insert(f.name);
    if (!userFunctions.count("main")) errors.push_back("the program has no main function");

    int index = 0;
    for (auto& f : icg::outputs) translateFunction(f, index++);

    if (!errors.empty()) {
        for (auto& e : errors) std::cerr << "MIPS error: " << e << "\n";
        return false;
    }

    string prog = sourceName;
    size_t dot = prog.find_last_of('.');
    if (dot != string::npos) prog = prog.substr(0, dot);

    o << "# MIPS assembly generated from " << sourceName << "\n";
    o << "# Simulator: MARS 4.5   (java -jar Mars4_5.jar nc " << prog << ".asm [pa arg1 arg2 ...])\n";
    o << "# Every TAC instruction is shown as a comment above its MIPS code.\n";
    o << "# Registers: $t0-$t5 values, $t6-$t9 scratch and addresses, $f0-$f7 floating point,\n";
    o << "#            $fp frame pointer, $sp stack pointer, $v0/$v1/$f0 results.\n";

    string functions = out.str();
    if (optimize) {
        int before = 0;
        for (char c : functions) before += c == '\n';
        functions = opt::peephole(functions);
        o << "# Optimised (-O1): TAC " << opt::stats.tacBefore << " -> " << opt::stats.tacAfter
          << " instructions; peephole removed or simplified MIPS instructions:\n";
        for (auto& [name, n] : opt::stats.applied)
            if (name.rfind("peephole", 0) == 0) o << "#   " << name << ": " << n << "\n";
    } else {
        o << "# Not optimised (-O0)\n";
    }
    o << "\n";

    std::ostringstream text;
    emitStartup(text, prog);
    text << functions;
    std::ostringstream rt;
    emitRuntime(rt);                                 // may add strings to the data section

    emitData(o);
    o << "prog_name:\t.asciiz \"" << prog << "\"\n\n";
    o << text.str();
    o << rt.str();
    return true;
}

} // namespace mips
