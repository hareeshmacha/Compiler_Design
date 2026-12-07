%{
/* Phase 3 parser: the Phase 2 grammar, extended with actions that build a
   syntax tree (ast.hpp). The intermediate code generator walks that tree.
   Grammar additions over Phase 2: enum / union definitions, anonymous
   structs, "struct Name var;", labelled statements, typedef names,
   short / long / unsigned, va_list / va_start / va_arg / va_end, and
   constructors written with the class name. */
#include <iostream>
#include <vector>
#include <string>
#include "semantic_types.hpp"
#include "symbol_table.hpp"
#include "ast.hpp"

extern int yylex();
extern int yylineno;
extern char* yytext;
void yyerror(const char* s);

extern std::vector<ParsedToken*> all_tokens;
extern bool parse_error;

/* Lexer hack: names declared with typedef become type names. */
static void registerTypedefs(Node* spec, Node* initList) {
    bool isTypedef = false;
    for (Node* k : spec->kids) if (k->kind == "flag" && k->val == "typedef") isTypedef = true;
    if (!isTypedef || !initList) return;
    for (Node* init : initList->kids)
        g_symTable.addSymbol(init->kids[0]->val, SymRole::TYPEDEF_NAME, "TYPEDEF");
}

/* Merge one more type specifier into the declaration specifiers
   ("unsigned int", "long long", "static int", ...). */
static Node* mergeSpec(Node* spec, Node* more) {
    const std::string& a = spec->val;
    const std::string& b = more->val;
    if (a.empty()) spec->val = b;
    else if (b == "int" && (a == "unsigned" || a == "short" || a == "long" || a == "long long" || a == "signed" || a.rfind("unsigned ", 0) == 0)) { /* keep a */ }
    else if (a == "long" && b == "long") spec->val = "long long";
    else if (a == "unsigned long" && b == "long") spec->val = "unsigned long long";
    else if (a == "long long" && b == "unsigned") spec->val = "unsigned long long";
    else if (a == "signed" && b == "char") spec->val = "signed char";
    else if (a == "unsigned" && (b == "char" || b == "short" || b == "long")) spec->val = "unsigned " + b;
    else if (a == "signed") spec->val = b;          /* signed int, signed short ... */
    else if (b == "unsigned" && (a == "char" || a == "short" || a == "long")) spec->val = "unsigned " + a;
    else if (a == "long" && b == "double") spec->val = "double";
    else spec->val = b;
    for (Node* k : more->kids) spec->add(k);
    return spec;
}
%}

%code requires {
#include "ast.hpp"
#include "semantic_types.hpp"
}

%union {
    ParsedToken* token_ptr;
    Node* node;
}

%token <token_ptr> IDENTIFIER TYPE_NAME CLASS_SCOPE
%token <token_ptr> INT CHAR FLOAT DOUBLE VOID SHORT LONG SIGNED UNSIGNED
%token <token_ptr> STRUCT ENUM UNION CLASS
%token <token_ptr> PUBLIC PRIVATE PROTECTED THIS
%token <token_ptr> STATIC TYPEDEF AUTO CONST VOLATILE
%token <token_ptr> IF ELSE FOR WHILE DO UNTIL SWITCH CASE DEFAULT
%token <token_ptr> BREAK CONTINUE GOTO RETURN
%token <token_ptr> PRINTF SCANF MALLOC FREE CALLOC REALLOC
%token <token_ptr> FILE_KW FOPEN FCLOSE FREAD FWRITE FPRINTF FSCANF FGETS FPUTS FEOF
%token <token_ptr> VA_LIST VA_START VA_ARG VA_END
%token <token_ptr> BOOL
%token <token_ptr> NEW DELETE SIZEOF FRIEND

%token <token_ptr> INT_LITERAL FLOAT_LITERAL CHAR_LITERAL STRING_LITERAL BOOL_LITERAL

%token <token_ptr> ARROW ELLIPSIS SCOPE_RES
%token <token_ptr> INC DEC SHL SHR
%token <token_ptr> LE_OP GE_OP EQ_OP NE_OP AND_OP OR_OP
%token <token_ptr> PLUS_ASSIGN MINUS_ASSIGN MUL_ASSIGN DIV_ASSIGN MOD_ASSIGN
%token <token_ptr> AND_ASSIGN OR_ASSIGN XOR_ASSIGN SHL_ASSIGN SHR_ASSIGN

%type <token_ptr> assign_op builtin_name
%type <node> program external_decl declaration declaration_specifiers type_specifier
%type <node> struct_or_class_specifier inheritance_opt struct_decl_list enumerator_list enumerator ctor_init_opt member_init_list member_init
%type <node> init_declarator_list_opt init_declarator_list init_declarator pointer_opt
%type <node> declarator direct_declarator initializer initializer_list initializer_item designator_list designator function_definition
%type <node> parameter_list_opt parameter_list parameter_decl compound_stmt block_item_list_opt
%type <node> block_item_list statement labeled_stmt expr_stmt selection_stmt iteration_stmt expr_opt jump_stmt
%type <node> expr assignment_expr constant_expr binary_expr unary_expr postfix_expr builtin_call
%type <node> argument_list_opt argument_list primary_expr type_name string_lit type_spec_list

/* Precedence Rules */
%right '=' PLUS_ASSIGN MINUS_ASSIGN MUL_ASSIGN DIV_ASSIGN MOD_ASSIGN AND_ASSIGN OR_ASSIGN XOR_ASSIGN SHL_ASSIGN SHR_ASSIGN
%right '?' ':'
%left OR_OP
%left AND_OP
%left '|'
%left '^'
%left '&'
%left EQ_OP NE_OP
%left '<' '>' LE_OP GE_OP
%left SHL SHR
%left '+' '-'
%left '*' '/' '%'
%right UMINUS ADDR DEREF CAST '!' '~' INC DEC
%nonassoc SIZEOF_TYPE   /* sizeof(int) + 1: the sizeof is complete at ')', not a cast of +1 */
%left '.' ARROW SCOPE_RES '(' '['
%nonassoc IFX
%nonassoc ELSE

%%

program:
      /* empty */            { $$ = mk("program"); g_root = $$; }
    | program external_decl  { $$ = $1->add($2); g_root = $$; }
    ;

external_decl:
      function_definition { $$ = $1; }
    | declaration         { $$ = $1; }
    | builtin_prototype   { $$ = nullptr; }   /* int printf(char *, ...);  -- already known */
    | error ';' { yyerrok; $$ = nullptr; }
    | error '}' { yyerrok; $$ = nullptr; }
    ;

declaration:
      declaration_specifiers init_declarator_list_opt ';' {
          registerTypedefs($1, $2);
          $$ = mk("decl", "", {$1, $2});
      }
    ;

declaration_specifiers:
      type_specifier                         { $$ = mk("spec", $1->val); for (Node* k : $1->kids) $$->add(k); }
    | declaration_specifiers type_specifier  { $$ = mergeSpec($1, $2); }
    | declaration_specifiers STATIC          { $$ = $1->add(mk("flag", "static")); }
    | declaration_specifiers CONST           { $$ = $1->add(mk("flag", "const")); }
    | STATIC                                 { $$ = mk("spec", "", {mk("flag", "static")}); }
    | CONST                                  { $$ = mk("spec", "", {mk("flag", "const")}); }
    | TYPEDEF                                { $$ = mk("spec", "", {mk("flag", "typedef")}); }
    | AUTO                                   { $$ = mk("spec", "auto"); }
    ;

type_specifier:
      INT      { $$ = mk("ts", "int"); }
    | CHAR     { $$ = mk("ts", "char"); }
    | FLOAT    { $$ = mk("ts", "float"); }
    | DOUBLE   { $$ = mk("ts", "double"); }
    | VOID     { $$ = mk("ts", "void"); }
    | BOOL     { $$ = mk("ts", "bool"); }
    | SHORT    { $$ = mk("ts", "short"); }
    | LONG     { $$ = mk("ts", "long"); }
    | SIGNED   { $$ = mk("ts", "signed"); }
    | UNSIGNED { $$ = mk("ts", "unsigned"); }
    | FILE_KW  { $$ = mk("ts", "FILE"); }
    | VA_LIST  { $$ = mk("ts", "va_list"); }
    | TYPE_NAME { $$ = mk("ts", "name:" + $1->lexeme); }
    | struct_or_class_specifier { $$ = mk("ts", $1->val, {$1}); }
    ;

/* A definition carries its body as a child; the spec's val names the type. */
struct_or_class_specifier:
      STRUCT IDENTIFIER '{' { g_symTable.addSymbol($2->lexeme, SymRole::STRUCT_TAG, "STRUCT"); g_symTable.enterScope(); }
        struct_decl_list '}' { g_symTable.exitScope(); $$ = mk("sdef", "struct:" + $2->lexeme, {$5}); }
    | STRUCT '{' { g_symTable.enterScope(); } struct_decl_list '}'
        { g_symTable.exitScope(); static int anon = 0; $$ = mk("sdef", "struct:__anon" + std::to_string(++anon), {$4}); }
    | UNION IDENTIFIER '{' { g_symTable.addSymbol($2->lexeme, SymRole::UNION_TAG, "UNION"); g_symTable.enterScope(); }
        struct_decl_list '}' { g_symTable.exitScope(); $$ = mk("sdef", "union:" + $2->lexeme, {$5}); }
    | UNION '{' { g_symTable.enterScope(); } struct_decl_list '}'
        { g_symTable.exitScope(); static int anon = 0; $$ = mk("sdef", "union:__anonu" + std::to_string(++anon), {$4}); }
    | CLASS IDENTIFIER { g_symTable.addSymbol($2->lexeme, SymRole::CLASS_TAG, "CLASS"); g_symTable.enterScope(); }
        inheritance_opt '{' struct_decl_list '}' { g_symTable.exitScope(); $$ = mk("sdef", "class:" + $2->lexeme, {$6, $4}); }
    | ENUM IDENTIFIER '{' enumerator_list '}'     { g_symTable.addSymbol($2->lexeme, SymRole::ENUM_TAG, "ENUM"); $$ = mk("edef", "enum:" + $2->lexeme, {$4}); }
    | ENUM IDENTIFIER '{' enumerator_list ',' '}' { g_symTable.addSymbol($2->lexeme, SymRole::ENUM_TAG, "ENUM"); $$ = mk("edef", "enum:" + $2->lexeme, {$4}); }
    | ENUM '{' enumerator_list '}'                { $$ = mk("edef", "enum:", {$3}); }
    | STRUCT IDENTIFIER { $$ = mk("sref", "struct:" + $2->lexeme); }
    | STRUCT TYPE_NAME  { $$ = mk("sref", "struct:" + $2->lexeme); }
    | UNION TYPE_NAME   { $$ = mk("sref", "union:" + $2->lexeme); }
    | CLASS TYPE_NAME   { $$ = mk("sref", "class:" + $2->lexeme); }
    | ENUM TYPE_NAME    { $$ = mk("sref", "enum:" + $2->lexeme); }
    ;

enumerator_list:
      enumerator                     { $$ = mk("enums", "", {$1}); }
    | enumerator_list ',' enumerator { $$ = $1->add($3); }
    ;

enumerator:
      IDENTIFIER                   { $$ = mk("enumc", $1->lexeme); }
    | IDENTIFIER '=' constant_expr { $$ = mk("enumc", $1->lexeme, {$3}); }
    ;

/* a prototype of a library function the compiler already knows */
builtin_prototype:
      declaration_specifiers builtin_name '(' { g_symTable.enterScope(); } parameter_list_opt ')' ';' { g_symTable.exitScope(); }
    | declaration_specifiers '*' builtin_name '(' { g_symTable.enterScope(); } parameter_list_opt ')' ';' { g_symTable.exitScope(); }
    ;

builtin_name:
      PRINTF | SCANF | MALLOC | FREE | CALLOC | REALLOC
    ;

inheritance_opt:
      /* empty */                { $$ = nullptr; }
    | ':' PUBLIC IDENTIFIER      { $$ = mk("inherit", $3->lexeme); }
    | ':' PRIVATE IDENTIFIER     { $$ = mk("inherit", $3->lexeme); }
    | ':' PROTECTED IDENTIFIER   { $$ = mk("inherit", $3->lexeme); }
    | ':' PUBLIC TYPE_NAME       { $$ = mk("inherit", $3->lexeme); }
    | ':' PRIVATE TYPE_NAME      { $$ = mk("inherit", $3->lexeme); }
    | ':' PROTECTED TYPE_NAME    { $$ = mk("inherit", $3->lexeme); }
    ;

struct_decl_list:
      /* empty */                          { $$ = mk("members"); }
    | struct_decl_list declaration         { $$ = $1->add($2); }
    | struct_decl_list PUBLIC ':'          { $$ = $1->add(mk("access", "public")); }
    | struct_decl_list PRIVATE ':'         { $$ = $1->add(mk("access", "private")); }
    | struct_decl_list PROTECTED ':'       { $$ = $1->add(mk("access", "protected")); }
    | struct_decl_list function_definition { $$ = $1->add($2); }
    | struct_decl_list ';'                 { $$ = $1; }      /* void f() { ... };  -- extra ';' */
    | struct_decl_list FRIEND declaration  { $$ = $1->add(mk("friend", "", {$3})); }   /* reported: not supported */
    | struct_decl_list FRIEND CLASS TYPE_NAME ';'  { $$ = $1->add(mk("friendclass", $4->lexeme)); }
    | struct_decl_list FRIEND CLASS IDENTIFIER ';' { $$ = $1->add(mk("friendclass", $4->lexeme)); }
    | struct_decl_list TYPE_NAME '(' { g_symTable.enterScope(); } parameter_list_opt ')' ctor_init_opt compound_stmt
        { g_symTable.exitScope(); $$ = $1->add(mk("ctor", $2->lexeme, {$5, $8, $7})); }
    | struct_decl_list '~' TYPE_NAME '(' ')' compound_stmt
        { $$ = $1->add(mk("dtor", $3->lexeme, {$6})); }
    ;

/* P(int a, int b) : x(a), y(b) { }   -- constructor initializer list */
ctor_init_opt:
      /* empty */            { $$ = nullptr; }
    | ':' member_init_list   { $$ = $2; }
    ;

member_init_list:
      member_init                      { $$ = mk("meminits", "", {$1}); }
    | member_init_list ',' member_init { $$ = $1->add($3); }
    ;

member_init:
      IDENTIFIER '(' argument_list_opt ')' { $$ = mk("meminit", $1->lexeme, {$3}); }
    ;

init_declarator_list_opt:
      /* empty */          { $$ = nullptr; }
    | init_declarator_list { $$ = $1; }
    ;

init_declarator_list:
      init_declarator                          { $$ = mk("inits", "", {$1}); }
    | init_declarator_list ',' init_declarator { $$ = $1->add($3); }
    ;

init_declarator:
      declarator                 { g_symTable.addSymbol($1->val, SymRole::VARIABLE, "VARIABLE"); $$ = mk("init", "", {$1}); }
    | declarator '=' initializer { g_symTable.addSymbol($1->val, SymRole::VARIABLE, "VARIABLE"); $$ = mk("init", "", {$1, $3}); }
    ;

/* "*" and "&" in order, e.g. "**" or "&" (reference) */
pointer_opt:
      /* empty */      { $$ = mk("ptr", ""); }
    | '*'              { $$ = mk("ptr", "*"); }
    | '&'              { $$ = mk("ptr", "&"); }
    | pointer_opt '*'  { $1->val += "*"; $$ = $1; }
    | pointer_opt '&'  { $1->val += "&"; $$ = $1; }
    | pointer_opt CONST { $$ = $1; }
    ;

/* dcl: val = name, kids[0] = ptr, kids[1..] = suffixes "arr" / "fn" */
declarator:
      pointer_opt direct_declarator {
          $$ = $2;
          $$->kids[0]->val = $1->val + $$->kids[0]->val;
      }
    ;

direct_declarator:
      IDENTIFIER                        { $$ = mk("dcl", $1->lexeme, {mk("ptr", "")}); }
    | IDENTIFIER SCOPE_RES IDENTIFIER   { $$ = mk("dcl", $1->lexeme + "::" + $3->lexeme, {mk("ptr", "")}); }
    | CLASS_SCOPE SCOPE_RES IDENTIFIER  { $$ = mk("dcl", $1->lexeme + "::" + $3->lexeme, {mk("ptr", "")}); }   /* void A::set(int) */
    | '(' declarator ')'                { $$ = mk("dcl", $2->val, {mk("ptr", ""), mk("inner", "", {$2})}); }  /* (*fp)(int) */
    | direct_declarator '[' ']'         { $$ = $1->add(mk("arr")); }
    | direct_declarator '[' expr ']'    { $$ = $1->add(mk("arr", "", {$3})); }
    | direct_declarator '(' parameter_list_opt ')' { $$ = $1->add($3); }
    | direct_declarator '(' argument_list ')'      { $$ = $1->add(mk("ctorargs", "", {$3})); }  /* Point p(1, 2) */
    ;

initializer:
      assignment_expr              { $$ = $1; }
    | '{' '}'                      { $$ = mk("ilist"); }   /* = {} : everything 0 */
    | '{' initializer_list '}'     { $$ = $2; }
    | '{' initializer_list ',' '}' { $$ = $2; }
    ;

initializer_list:
      initializer_item                      { $$ = mk("ilist", "", {$1}); }
    | initializer_list ',' initializer_item { $$ = $1->add($3); }
    ;

/* [4] = 9   .re = 1.0   .in.x = 3   (designated initializers) */
initializer_item:
      initializer                   { $$ = $1; }
    | designator_list '=' initializer { $$ = $1->add($3); }
    ;

designator_list:
      designator                 { $$ = mk("desig", "", {$1}); }
    | designator_list designator { $$ = $1->add($2); }
    ;

designator:
      '[' constant_expr ']' { $$ = mk("didx", "", {$2}); }
    | '.' IDENTIFIER        { $$ = mk("dfield", $2->lexeme); }
    ;

function_definition:
      declaration_specifiers declarator compound_stmt {
          g_symTable.addSymbol($2->val, SymRole::PROCEDURE, "PROCEDURE");
          $$ = mk("func", "", {$1, $2, $3});
      }
    | declaration_specifiers declarator CONST compound_stmt {      /* const method */
          g_symTable.addSymbol($2->val, SymRole::PROCEDURE, "PROCEDURE");
          $$ = mk("func", "", {$1, $2, $4});
      }
    ;

parameter_list_opt:
      /* empty */    { $$ = mk("fn"); }
    | parameter_list { $$ = $1; }
    ;

parameter_list:
      parameter_decl                    { $$ = mk("fn", "", {$1}); }
    | parameter_list ',' parameter_decl { $$ = $1->add($3); }
    | parameter_list ',' ELLIPSIS       { $1->val = "..."; $$ = $1; }
    ;

parameter_decl:
      declaration_specifiers declarator { g_symTable.addSymbol($2->val, SymRole::PARAMETER, "PARAMETER"); $$ = mk("param", "", {$1, $2}); }
    | declaration_specifiers pointer_opt { $$ = mk("param", "", {$1, mk("dcl", "", {$2})}); }
    ;

compound_stmt:
      '{' { g_symTable.enterScope(); } block_item_list_opt '}' { g_symTable.exitScope(); $$ = $3; }
    ;

block_item_list_opt:
      /* empty */     { $$ = mk("block"); }
    | block_item_list { $$ = $1; }
    ;

block_item_list:
      statement                 { $$ = mk("block", "", {$1}); }
    | block_item_list statement { $$ = $1->add($2); }
    ;

statement:
      compound_stmt  { $$ = $1; }
    | labeled_stmt   { $$ = $1; }
    | expr_stmt      { $$ = $1; }
    | selection_stmt { $$ = $1; }
    | iteration_stmt { $$ = $1; }
    | jump_stmt      { $$ = $1; }
    | declaration    { $$ = $1; }
    ;

labeled_stmt:
      IDENTIFIER ':' statement { $$ = mk("label", $1->lexeme, {$3}); }
    ;

expr_stmt:
      ';'      { $$ = mk("empty"); }
    | expr ';' { $$ = mk("exprstmt", "", {$1}); }
    ;

selection_stmt:
      IF '(' expr ')' statement %prec IFX       { $$ = mk("if", "", {$3, $5}); }
    | IF '(' expr ')' statement ELSE statement  { $$ = mk("ifelse", "", {$3, $5, $7}); }
    | SWITCH '(' expr ')' compound_stmt         { $$ = mk("switch", "", {$3, $5}); }
    | CASE constant_expr ':' statement          { $$ = mk("case", "", {$2, $4}); }
    | DEFAULT ':' statement                     { $$ = mk("default", "", {$3}); }
    ;

iteration_stmt:
      WHILE '(' expr ')' statement              { $$ = mk("while", "", {$3, $5}); }
    | DO statement WHILE '(' expr ')' ';'       { $$ = mk("dowhile", "", {$2, $5}); }
    | UNTIL '(' expr ')' statement              { $$ = mk("until", "", {$3, $5}); }
    | FOR '(' expr_stmt expr_stmt expr_opt ')' statement   { $$ = mk("for", "", {$3, $4, $5, $7}); }
    | FOR '(' declaration expr_stmt expr_opt ')' statement { $$ = mk("for", "", {$3, $4, $5, $7}); }
    ;

expr_opt:
      /* empty */ { $$ = mk("empty"); }
    | expr        { $$ = $1; }
    ;

jump_stmt:
      BREAK ';'           { $$ = mk("break"); }
    | CONTINUE ';'        { $$ = mk("continue"); }
    | RETURN ';'          { $$ = mk("return"); }
    | RETURN expr ';'     { $$ = mk("return", "", {$2}); }
    | GOTO IDENTIFIER ';' { $$ = mk("goto", $2->lexeme); }
    ;

expr:
      assignment_expr          { $$ = $1; }
    | expr ',' assignment_expr { $$ = mk("comma", "", {$1, $3}); }
    ;

assignment_expr:
      binary_expr                              { $$ = $1; }
    | unary_expr assign_op assignment_expr     { $$ = mk("assign", $2->lexeme, {$1, $3}); }
    ;

assign_op:
      '=' { $$ = new ParsedToken("=", "=", yylineno); }
    | PLUS_ASSIGN | MINUS_ASSIGN | MUL_ASSIGN | DIV_ASSIGN | MOD_ASSIGN
    | AND_ASSIGN | OR_ASSIGN | XOR_ASSIGN | SHL_ASSIGN | SHR_ASSIGN
    ;

constant_expr:
      binary_expr { $$ = $1; }
    ;

binary_expr:
      binary_expr OR_OP binary_expr  { $$ = mk("or", "||", {$1, $3}); }
    | binary_expr AND_OP binary_expr { $$ = mk("and", "&&", {$1, $3}); }
    | binary_expr '|' binary_expr    { $$ = mk("bin", "|", {$1, $3}); }
    | binary_expr '^' binary_expr    { $$ = mk("bin", "^", {$1, $3}); }
    | binary_expr '&' binary_expr    { $$ = mk("bin", "&", {$1, $3}); }
    | binary_expr EQ_OP binary_expr  { $$ = mk("rel", "==", {$1, $3}); }
    | binary_expr NE_OP binary_expr  { $$ = mk("rel", "!=", {$1, $3}); }
    | binary_expr '<' binary_expr    { $$ = mk("rel", "<", {$1, $3}); }
    | binary_expr '>' binary_expr    { $$ = mk("rel", ">", {$1, $3}); }
    | binary_expr LE_OP binary_expr  { $$ = mk("rel", "<=", {$1, $3}); }
    | binary_expr GE_OP binary_expr  { $$ = mk("rel", ">=", {$1, $3}); }
    | binary_expr SHL binary_expr    { $$ = mk("bin", "<<", {$1, $3}); }
    | binary_expr SHR binary_expr    { $$ = mk("bin", ">>", {$1, $3}); }
    | binary_expr '+' binary_expr    { $$ = mk("bin", "+", {$1, $3}); }
    | binary_expr '-' binary_expr    { $$ = mk("bin", "-", {$1, $3}); }
    | binary_expr '*' binary_expr    { $$ = mk("bin", "*", {$1, $3}); }
    | binary_expr '/' binary_expr    { $$ = mk("bin", "/", {$1, $3}); }
    | binary_expr '%' binary_expr    { $$ = mk("bin", "%", {$1, $3}); }
    | binary_expr '?' expr ':' binary_expr { $$ = mk("ternary", "", {$1, $3, $5}); }
    | unary_expr                     { $$ = $1; }
    ;

/* (unsigned int) x, sizeof(long long), va_arg(ap, unsigned char) */
type_spec_list:
      type_specifier                { $$ = mk("spec", $1->val); for (Node* k : $1->kids) $$->add(k); }
    | CONST type_specifier          { $$ = mk("spec", $2->val); for (Node* k : $2->kids) $$->add(k); }
    | type_spec_list type_specifier { $$ = mergeSpec($1, $2); }
    | type_spec_list CONST          { $$ = $1; }
    ;

type_name:
      type_spec_list pointer_opt { $$ = mk("tname", "", {$1, $2}); }
    ;

unary_expr:
      postfix_expr        { $$ = $1; }
    | INC unary_expr      { $$ = mk("preinc", "", {$2}); }
    | DEC unary_expr      { $$ = mk("predec", "", {$2}); }
    | '&' unary_expr      { $$ = mk("addr", "", {$2}); }
    | '*' unary_expr      { $$ = mk("deref", "", {$2}); }
    | '+' unary_expr      { $$ = $2; }
    | '-' unary_expr      { $$ = mk("neg", "", {$2}); }
    | '!' unary_expr      { $$ = mk("not", "", {$2}); }
    | '~' unary_expr      { $$ = mk("bnot", "", {$2}); }
    | '(' type_name ')' unary_expr %prec CAST { $$ = mk("cast", "", {$2, $4}); }
    | SIZEOF unary_expr   { $$ = mk("sizeofe", "", {$2}); }
    | SIZEOF '(' type_name ')' %prec SIZEOF_TYPE { $$ = mk("sizeoft", "", {$3}); }
    | NEW type_specifier  { $$ = mk("new", "", {mk("tname", "", {mk("spec", $2->val), mk("ptr", "")})}); }
    | NEW type_specifier '(' argument_list_opt ')' { $$ = mk("new", "", {mk("tname", "", {mk("spec", $2->val), mk("ptr", "")}), $4}); }
    | NEW type_specifier '[' expr ']' { $$ = mk("newarr", "", {mk("tname", "", {mk("spec", $2->val), mk("ptr", "")}), $4}); }
    | DELETE unary_expr   { $$ = mk("delete", "", {$2}); }
    | DELETE '[' ']' unary_expr { $$ = mk("delete", "[]", {$4}); }
    ;

postfix_expr:
      primary_expr                  { $$ = $1; }
    | postfix_expr '[' expr ']'     { $$ = mk("index", "", {$1, $3}); }
    | postfix_expr '(' argument_list_opt ')' { $$ = mk("call", "", {$1, $3}); }
    | postfix_expr '.' IDENTIFIER   { $$ = mk("dot", $3->lexeme, {$1}); }
    | postfix_expr ARROW IDENTIFIER { $$ = mk("arrow", $3->lexeme, {$1}); }
    | postfix_expr SCOPE_RES IDENTIFIER { $$ = mk("scope", $3->lexeme, {$1}); }
    | postfix_expr INC              { $$ = mk("postinc", "", {$1}); }
    | postfix_expr DEC              { $$ = mk("postdec", "", {$1}); }
    | builtin_call                  { $$ = $1; }
    ;

builtin_call:
      PRINTF '(' argument_list_opt ')'  { $$ = mk("builtin", "printf", {$3}); }
    | SCANF '(' argument_list_opt ')'   { $$ = mk("builtin", "scanf", {$3}); }
    | MALLOC '(' argument_list_opt ')'  { $$ = mk("builtin", "malloc", {$3}); }
    | FREE '(' argument_list_opt ')'    { $$ = mk("builtin", "free", {$3}); }
    | CALLOC '(' argument_list_opt ')'  { $$ = mk("builtin", "calloc", {$3}); }
    | REALLOC '(' argument_list_opt ')' { $$ = mk("builtin", "realloc", {$3}); }
    | FOPEN '(' argument_list_opt ')'   { $$ = mk("builtin", "fopen", {$3}); }
    | FCLOSE '(' argument_list_opt ')'  { $$ = mk("builtin", "fclose", {$3}); }
    | FREAD '(' argument_list_opt ')'   { $$ = mk("builtin", "fread", {$3}); }
    | FWRITE '(' argument_list_opt ')'  { $$ = mk("builtin", "fwrite", {$3}); }
    | FPRINTF '(' argument_list_opt ')' { $$ = mk("builtin", "fprintf", {$3}); }
    | FSCANF '(' argument_list_opt ')'  { $$ = mk("builtin", "fscanf", {$3}); }
    | FGETS '(' argument_list_opt ')'   { $$ = mk("builtin", "fgets", {$3}); }
    | FPUTS '(' argument_list_opt ')'   { $$ = mk("builtin", "fputs", {$3}); }
    | FEOF '(' argument_list_opt ')'    { $$ = mk("builtin", "feof", {$3}); }
    | VA_START '(' argument_list_opt ')' { $$ = mk("vastart", "", {$3}); }
    | VA_END '(' argument_list_opt ')'   { $$ = mk("vaend", "", {$3}); }
    | VA_ARG '(' assignment_expr ',' type_name ')' { $$ = mk("vaarg", "", {$3, $5}); }
    ;

argument_list_opt:
      /* empty */   { $$ = mk("args"); }
    | argument_list { $$ = $1; }
    ;

argument_list:
      assignment_expr                   { $$ = mk("args", "", {$1}); }
    | argument_list ',' assignment_expr { $$ = $1->add($3); }
    ;

primary_expr:
      IDENTIFIER     { $$ = mk("id", $1->lexeme); }
    | INT_LITERAL    { $$ = mk("num", $1->lexeme); }
    | FLOAT_LITERAL  { $$ = mk("fnum", $1->lexeme); }
    | CHAR_LITERAL   { $$ = mk("chr", $1->lexeme); }
    | string_lit     { $$ = $1; }
    | BOOL_LITERAL   { $$ = mk("num", $1->lexeme == "true" ? "1" : "0"); }
    | THIS           { $$ = mk("id", "this"); }
    | CLASS_SCOPE SCOPE_RES IDENTIFIER { $$ = mk("scope", $3->lexeme, {mk("id", $1->lexeme)}); }   /* reported: not supported */
    | '(' expr ')'   { $$ = $2; }
    ;

/* "adj" "acent" is one string: "adjacent" */
string_lit:
      STRING_LITERAL            { $$ = mk("str", $1->lexeme); }
    | string_lit STRING_LITERAL { $1->val = $1->val.substr(0, $1->val.size() - 1) + $2->lexeme.substr(1); $$ = $1; }
    ;

%%

void yyerror(const char* s) {
    std::cerr << "Syntax error on line " << yylineno << ": " << s << " near '" << yytext << "'\n";
    parse_error = true;
}
