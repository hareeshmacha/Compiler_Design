#ifndef TAC_HPP
#define TAC_HPP

#include <string>
#include <vector>
#include <ostream>

struct Type;

// One three-address instruction stored as a quadruple (op, arg1, arg2, result).
// Jumps keep their target as an instruction number in `target`, so that
// backpatching can fill it in after the target is known.
struct Quad {
    std::string op;     // see Quad::text() for every op
    std::string arg1;
    std::string arg2;
    std::string result;
    int target = -1;    // jump destination (instruction number), -1 = not yet known
    Type* ty = nullptr; // type the instruction works on (not printed): the stored type for
                        // = / istore / store, the argument type for param, the compared
                        // type for if, the source type for cast. Used by the code generator.
    std::string text() const;
};

// The code of one function, numbered from 1.
class QuadList {
public:
    std::vector<Quad> code;

    int nextInstr() const { return (int)code.size() + 1; }
    int emit(const std::string& op, const std::string& a1 = "", const std::string& a2 = "",
             const std::string& res = "");
    int emitJump(const std::string& op, const std::string& a1 = "", const std::string& a2 = "",
                 const std::string& rel = "");
    Quad& at(int instr) { return code[instr - 1]; }

    // --- backpatching (Dragon Book 6.7) ---
    static std::vector<int> makeList(int instr) { return {instr}; }
    static std::vector<int> merge(const std::vector<int>& a, const std::vector<int>& b);
    void backpatch(const std::vector<int>& list, int target);

    void print(std::ostream& out) const;
};

#endif
