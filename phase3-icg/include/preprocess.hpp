#ifndef PREPROCESS_HPP
#define PREPROCESS_HPP

#include <string>

// A small preprocessor run before lexing:
//   #include ...            dropped (library functions are built in)
//   #define NAME text       NAME replaced by text in the rest of the file
//   other # lines           dropped
// Directive lines become empty lines, so line numbers in messages stay right.
std::string preprocess(const std::string& source);

#endif
