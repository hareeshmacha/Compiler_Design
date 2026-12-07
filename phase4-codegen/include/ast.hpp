#ifndef AST_HPP
#define AST_HPP

#include <string>
#include <vector>
#include <initializer_list>

// A small syntax tree built by the parser actions and walked by the
// intermediate code generator (icg.cpp).
//   kind : what the node is ("if", "bin", "id", "decl", ...)
//   val  : extra text (operator, identifier name, literal text)
//   kids : children, meaning depends on kind (see parser.y)
struct Node {
    std::string kind;
    std::string val;
    int line;
    std::vector<Node*> kids;

    Node(const std::string& k, const std::string& v, int ln) : kind(k), val(v), line(ln) {}
    Node* add(Node* n) { if (n) kids.push_back(n); return this; }
    Node* kid(size_t i) const { return i < kids.size() ? kids[i] : nullptr; }
};

Node* mk(const std::string& kind, const std::string& val = "", std::initializer_list<Node*> kids = {});

extern Node* g_root;      // set by the parser when the whole program is reduced
extern int yylineno;

#endif
