#include "ast.hpp"

Node* g_root = nullptr;

Node* mk(const std::string& kind, const std::string& val, std::initializer_list<Node*> kids) {
    Node* n = new Node(kind, val, yylineno);
    for (Node* k : kids) n->add(k);
    return n;
}
