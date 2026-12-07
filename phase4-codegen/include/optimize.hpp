#ifndef OPTIMIZE_HPP
#define OPTIMIZE_HPP

// Optimisation of the three-address code (between Phase 3 and Phase 4),
// and peephole optimisation of the generated MIPS.
//
// TAC optimisations (machine independent), repeated until nothing changes:
//   1. constant folding            t1 = 4 * 8          ->  t1 = 32
//   2. algebraic simplification    t1 = x + 0          ->  t1 = x
//                                  t1 = x * 0          ->  t1 = 0
//   3. strength reduction          t1 = x * 8          ->  t1 = x << 3
//                                  t1 = u / 4 (unsigned) -> t1 = u >> 2
//   4. constant propagation        x = 5; t1 = x + 1   ->  t1 = 5 + 1  (-> 6)
//   5. copy propagation            y = x; t1 = y * 2   ->  t1 = x * 2
//   6. constant conditions         if 3 < 5 goto 9     ->  goto 9
//   7. copy forwarding             t1 = a + b; s = t1  ->  s = a + b
//   8. dead code elimination       values never used, unreachable code
//   9. jump optimisation           jump to a jump, goto the next instruction,
//                                  "if c goto L1; goto L2; L1:" -> "if !c goto L2"
//  10. unused temporaries are removed from the frame
//
// MIPS peephole optimisations (on the generated assembly):
//   a. redundant load elimination: a value just stored (or loaded) is reused
//      from its register instead of being loaded again from memory
//   b. "j L" directly before "L:" is removed
//   c. "move $r, $r" is removed
//   d. comparisons with 0 use $zero instead of loading 0 into a register

#include <string>
#include <map>

namespace opt {

struct Stats {
    int tacBefore = 0, tacAfter = 0;            // TAC instructions in all functions
    int mipsRemoved = 0;                        // MIPS instructions removed by the peephole pass
    std::map<std::string, int> applied;         // how often each optimisation was applied
};

extern Stats stats;

void optimizeTAC();                             // optimises icg::outputs in place
std::string peephole(const std::string& asmText);

} // namespace opt

#endif
