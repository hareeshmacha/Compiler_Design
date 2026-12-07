#ifndef ICG_HPP
#define ICG_HPP

#include <ostream>
#include <string>
#include "ast.hpp"

// Walks the syntax tree and writes the three-address code of the whole
// program to `out`. Returns false (and prints messages to stderr) when the
// program uses something the generator cannot translate.
bool generateIR(Node* program, const std::string& sourceName, std::ostream& out);

#endif
