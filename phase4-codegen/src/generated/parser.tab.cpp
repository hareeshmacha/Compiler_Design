/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 1 "src/parser.y"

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

#line 123 "src/generated/parser.tab.cpp"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "parser.tab.hpp"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_IDENTIFIER = 3,                 /* IDENTIFIER  */
  YYSYMBOL_TYPE_NAME = 4,                  /* TYPE_NAME  */
  YYSYMBOL_CLASS_SCOPE = 5,                /* CLASS_SCOPE  */
  YYSYMBOL_INT = 6,                        /* INT  */
  YYSYMBOL_CHAR = 7,                       /* CHAR  */
  YYSYMBOL_FLOAT = 8,                      /* FLOAT  */
  YYSYMBOL_DOUBLE = 9,                     /* DOUBLE  */
  YYSYMBOL_VOID = 10,                      /* VOID  */
  YYSYMBOL_SHORT = 11,                     /* SHORT  */
  YYSYMBOL_LONG = 12,                      /* LONG  */
  YYSYMBOL_SIGNED = 13,                    /* SIGNED  */
  YYSYMBOL_UNSIGNED = 14,                  /* UNSIGNED  */
  YYSYMBOL_STRUCT = 15,                    /* STRUCT  */
  YYSYMBOL_ENUM = 16,                      /* ENUM  */
  YYSYMBOL_UNION = 17,                     /* UNION  */
  YYSYMBOL_CLASS = 18,                     /* CLASS  */
  YYSYMBOL_PUBLIC = 19,                    /* PUBLIC  */
  YYSYMBOL_PRIVATE = 20,                   /* PRIVATE  */
  YYSYMBOL_PROTECTED = 21,                 /* PROTECTED  */
  YYSYMBOL_THIS = 22,                      /* THIS  */
  YYSYMBOL_STATIC = 23,                    /* STATIC  */
  YYSYMBOL_TYPEDEF = 24,                   /* TYPEDEF  */
  YYSYMBOL_AUTO = 25,                      /* AUTO  */
  YYSYMBOL_CONST = 26,                     /* CONST  */
  YYSYMBOL_VOLATILE = 27,                  /* VOLATILE  */
  YYSYMBOL_IF = 28,                        /* IF  */
  YYSYMBOL_ELSE = 29,                      /* ELSE  */
  YYSYMBOL_FOR = 30,                       /* FOR  */
  YYSYMBOL_WHILE = 31,                     /* WHILE  */
  YYSYMBOL_DO = 32,                        /* DO  */
  YYSYMBOL_UNTIL = 33,                     /* UNTIL  */
  YYSYMBOL_SWITCH = 34,                    /* SWITCH  */
  YYSYMBOL_CASE = 35,                      /* CASE  */
  YYSYMBOL_DEFAULT = 36,                   /* DEFAULT  */
  YYSYMBOL_BREAK = 37,                     /* BREAK  */
  YYSYMBOL_CONTINUE = 38,                  /* CONTINUE  */
  YYSYMBOL_GOTO = 39,                      /* GOTO  */
  YYSYMBOL_RETURN = 40,                    /* RETURN  */
  YYSYMBOL_PRINTF = 41,                    /* PRINTF  */
  YYSYMBOL_SCANF = 42,                     /* SCANF  */
  YYSYMBOL_MALLOC = 43,                    /* MALLOC  */
  YYSYMBOL_FREE = 44,                      /* FREE  */
  YYSYMBOL_CALLOC = 45,                    /* CALLOC  */
  YYSYMBOL_REALLOC = 46,                   /* REALLOC  */
  YYSYMBOL_FILE_KW = 47,                   /* FILE_KW  */
  YYSYMBOL_FOPEN = 48,                     /* FOPEN  */
  YYSYMBOL_FCLOSE = 49,                    /* FCLOSE  */
  YYSYMBOL_FREAD = 50,                     /* FREAD  */
  YYSYMBOL_FWRITE = 51,                    /* FWRITE  */
  YYSYMBOL_FPRINTF = 52,                   /* FPRINTF  */
  YYSYMBOL_FSCANF = 53,                    /* FSCANF  */
  YYSYMBOL_FGETS = 54,                     /* FGETS  */
  YYSYMBOL_FPUTS = 55,                     /* FPUTS  */
  YYSYMBOL_FEOF = 56,                      /* FEOF  */
  YYSYMBOL_VA_LIST = 57,                   /* VA_LIST  */
  YYSYMBOL_VA_START = 58,                  /* VA_START  */
  YYSYMBOL_VA_ARG = 59,                    /* VA_ARG  */
  YYSYMBOL_VA_END = 60,                    /* VA_END  */
  YYSYMBOL_BOOL = 61,                      /* BOOL  */
  YYSYMBOL_NEW = 62,                       /* NEW  */
  YYSYMBOL_DELETE = 63,                    /* DELETE  */
  YYSYMBOL_SIZEOF = 64,                    /* SIZEOF  */
  YYSYMBOL_FRIEND = 65,                    /* FRIEND  */
  YYSYMBOL_INT_LITERAL = 66,               /* INT_LITERAL  */
  YYSYMBOL_FLOAT_LITERAL = 67,             /* FLOAT_LITERAL  */
  YYSYMBOL_CHAR_LITERAL = 68,              /* CHAR_LITERAL  */
  YYSYMBOL_STRING_LITERAL = 69,            /* STRING_LITERAL  */
  YYSYMBOL_BOOL_LITERAL = 70,              /* BOOL_LITERAL  */
  YYSYMBOL_ARROW = 71,                     /* ARROW  */
  YYSYMBOL_ELLIPSIS = 72,                  /* ELLIPSIS  */
  YYSYMBOL_SCOPE_RES = 73,                 /* SCOPE_RES  */
  YYSYMBOL_INC = 74,                       /* INC  */
  YYSYMBOL_DEC = 75,                       /* DEC  */
  YYSYMBOL_SHL = 76,                       /* SHL  */
  YYSYMBOL_SHR = 77,                       /* SHR  */
  YYSYMBOL_LE_OP = 78,                     /* LE_OP  */
  YYSYMBOL_GE_OP = 79,                     /* GE_OP  */
  YYSYMBOL_EQ_OP = 80,                     /* EQ_OP  */
  YYSYMBOL_NE_OP = 81,                     /* NE_OP  */
  YYSYMBOL_AND_OP = 82,                    /* AND_OP  */
  YYSYMBOL_OR_OP = 83,                     /* OR_OP  */
  YYSYMBOL_PLUS_ASSIGN = 84,               /* PLUS_ASSIGN  */
  YYSYMBOL_MINUS_ASSIGN = 85,              /* MINUS_ASSIGN  */
  YYSYMBOL_MUL_ASSIGN = 86,                /* MUL_ASSIGN  */
  YYSYMBOL_DIV_ASSIGN = 87,                /* DIV_ASSIGN  */
  YYSYMBOL_MOD_ASSIGN = 88,                /* MOD_ASSIGN  */
  YYSYMBOL_AND_ASSIGN = 89,                /* AND_ASSIGN  */
  YYSYMBOL_OR_ASSIGN = 90,                 /* OR_ASSIGN  */
  YYSYMBOL_XOR_ASSIGN = 91,                /* XOR_ASSIGN  */
  YYSYMBOL_SHL_ASSIGN = 92,                /* SHL_ASSIGN  */
  YYSYMBOL_SHR_ASSIGN = 93,                /* SHR_ASSIGN  */
  YYSYMBOL_94_ = 94,                       /* '='  */
  YYSYMBOL_95_ = 95,                       /* '?'  */
  YYSYMBOL_96_ = 96,                       /* ':'  */
  YYSYMBOL_97_ = 97,                       /* '|'  */
  YYSYMBOL_98_ = 98,                       /* '^'  */
  YYSYMBOL_99_ = 99,                       /* '&'  */
  YYSYMBOL_100_ = 100,                     /* '<'  */
  YYSYMBOL_101_ = 101,                     /* '>'  */
  YYSYMBOL_102_ = 102,                     /* '+'  */
  YYSYMBOL_103_ = 103,                     /* '-'  */
  YYSYMBOL_104_ = 104,                     /* '*'  */
  YYSYMBOL_105_ = 105,                     /* '/'  */
  YYSYMBOL_106_ = 106,                     /* '%'  */
  YYSYMBOL_UMINUS = 107,                   /* UMINUS  */
  YYSYMBOL_ADDR = 108,                     /* ADDR  */
  YYSYMBOL_DEREF = 109,                    /* DEREF  */
  YYSYMBOL_CAST = 110,                     /* CAST  */
  YYSYMBOL_111_ = 111,                     /* '!'  */
  YYSYMBOL_112_ = 112,                     /* '~'  */
  YYSYMBOL_SIZEOF_TYPE = 113,              /* SIZEOF_TYPE  */
  YYSYMBOL_114_ = 114,                     /* '.'  */
  YYSYMBOL_115_ = 115,                     /* '('  */
  YYSYMBOL_116_ = 116,                     /* '['  */
  YYSYMBOL_IFX = 117,                      /* IFX  */
  YYSYMBOL_118_ = 118,                     /* ';'  */
  YYSYMBOL_119_ = 119,                     /* '}'  */
  YYSYMBOL_120_ = 120,                     /* '{'  */
  YYSYMBOL_121_ = 121,                     /* ','  */
  YYSYMBOL_122_ = 122,                     /* ')'  */
  YYSYMBOL_123_ = 123,                     /* ']'  */
  YYSYMBOL_YYACCEPT = 124,                 /* $accept  */
  YYSYMBOL_program = 125,                  /* program  */
  YYSYMBOL_external_decl = 126,            /* external_decl  */
  YYSYMBOL_declaration = 127,              /* declaration  */
  YYSYMBOL_declaration_specifiers = 128,   /* declaration_specifiers  */
  YYSYMBOL_type_specifier = 129,           /* type_specifier  */
  YYSYMBOL_struct_or_class_specifier = 130, /* struct_or_class_specifier  */
  YYSYMBOL_131_1 = 131,                    /* $@1  */
  YYSYMBOL_132_2 = 132,                    /* $@2  */
  YYSYMBOL_133_3 = 133,                    /* $@3  */
  YYSYMBOL_134_4 = 134,                    /* $@4  */
  YYSYMBOL_135_5 = 135,                    /* $@5  */
  YYSYMBOL_enumerator_list = 136,          /* enumerator_list  */
  YYSYMBOL_enumerator = 137,               /* enumerator  */
  YYSYMBOL_builtin_prototype = 138,        /* builtin_prototype  */
  YYSYMBOL_139_6 = 139,                    /* $@6  */
  YYSYMBOL_140_7 = 140,                    /* $@7  */
  YYSYMBOL_builtin_name = 141,             /* builtin_name  */
  YYSYMBOL_inheritance_opt = 142,          /* inheritance_opt  */
  YYSYMBOL_struct_decl_list = 143,         /* struct_decl_list  */
  YYSYMBOL_144_8 = 144,                    /* $@8  */
  YYSYMBOL_ctor_init_opt = 145,            /* ctor_init_opt  */
  YYSYMBOL_member_init_list = 146,         /* member_init_list  */
  YYSYMBOL_member_init = 147,              /* member_init  */
  YYSYMBOL_init_declarator_list_opt = 148, /* init_declarator_list_opt  */
  YYSYMBOL_init_declarator_list = 149,     /* init_declarator_list  */
  YYSYMBOL_init_declarator = 150,          /* init_declarator  */
  YYSYMBOL_pointer_opt = 151,              /* pointer_opt  */
  YYSYMBOL_declarator = 152,               /* declarator  */
  YYSYMBOL_direct_declarator = 153,        /* direct_declarator  */
  YYSYMBOL_initializer = 154,              /* initializer  */
  YYSYMBOL_initializer_list = 155,         /* initializer_list  */
  YYSYMBOL_initializer_item = 156,         /* initializer_item  */
  YYSYMBOL_designator_list = 157,          /* designator_list  */
  YYSYMBOL_designator = 158,               /* designator  */
  YYSYMBOL_function_definition = 159,      /* function_definition  */
  YYSYMBOL_parameter_list_opt = 160,       /* parameter_list_opt  */
  YYSYMBOL_parameter_list = 161,           /* parameter_list  */
  YYSYMBOL_parameter_decl = 162,           /* parameter_decl  */
  YYSYMBOL_compound_stmt = 163,            /* compound_stmt  */
  YYSYMBOL_164_9 = 164,                    /* $@9  */
  YYSYMBOL_block_item_list_opt = 165,      /* block_item_list_opt  */
  YYSYMBOL_block_item_list = 166,          /* block_item_list  */
  YYSYMBOL_statement = 167,                /* statement  */
  YYSYMBOL_labeled_stmt = 168,             /* labeled_stmt  */
  YYSYMBOL_expr_stmt = 169,                /* expr_stmt  */
  YYSYMBOL_selection_stmt = 170,           /* selection_stmt  */
  YYSYMBOL_iteration_stmt = 171,           /* iteration_stmt  */
  YYSYMBOL_expr_opt = 172,                 /* expr_opt  */
  YYSYMBOL_jump_stmt = 173,                /* jump_stmt  */
  YYSYMBOL_expr = 174,                     /* expr  */
  YYSYMBOL_assignment_expr = 175,          /* assignment_expr  */
  YYSYMBOL_assign_op = 176,                /* assign_op  */
  YYSYMBOL_constant_expr = 177,            /* constant_expr  */
  YYSYMBOL_binary_expr = 178,              /* binary_expr  */
  YYSYMBOL_type_spec_list = 179,           /* type_spec_list  */
  YYSYMBOL_type_name = 180,                /* type_name  */
  YYSYMBOL_unary_expr = 181,               /* unary_expr  */
  YYSYMBOL_postfix_expr = 182,             /* postfix_expr  */
  YYSYMBOL_builtin_call = 183,             /* builtin_call  */
  YYSYMBOL_argument_list_opt = 184,        /* argument_list_opt  */
  YYSYMBOL_argument_list = 185,            /* argument_list  */
  YYSYMBOL_primary_expr = 186,             /* primary_expr  */
  YYSYMBOL_string_lit = 187                /* string_lit  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_int16 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if !defined yyoverflow

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* !defined yyoverflow */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  2
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   2366

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  124
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  64
/* YYNRULES -- Number of rules.  */
#define YYNRULES  263
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  508

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   354


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   111,     2,     2,     2,   106,    99,     2,
     115,   122,   104,   102,   121,   103,   114,   105,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,    96,   118,
     100,    94,   101,    95,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   116,     2,   123,    98,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   120,    97,   119,   112,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,    88,    89,    90,    91,    92,    93,   107,
     108,   109,   110,   113,   117
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   116,   116,   117,   121,   122,   123,   124,   125,   129,
     136,   137,   138,   139,   140,   141,   142,   143,   147,   148,
     149,   150,   151,   152,   153,   154,   155,   156,   157,   158,
     159,   160,   165,   165,   167,   167,   169,   169,   171,   171,
     173,   173,   175,   176,   177,   178,   179,   180,   181,   182,
     186,   187,   191,   192,   197,   197,   198,   198,   202,   202,
     202,   202,   202,   202,   206,   207,   208,   209,   210,   211,
     212,   216,   217,   218,   219,   220,   221,   222,   223,   224,
     225,   226,   226,   228,   234,   235,   239,   240,   244,   248,
     249,   253,   254,   258,   259,   264,   265,   266,   267,   268,
     269,   274,   281,   282,   283,   284,   285,   286,   287,   288,
     292,   293,   294,   295,   299,   300,   305,   306,   310,   311,
     315,   316,   320,   324,   331,   332,   336,   337,   338,   342,
     343,   347,   347,   351,   352,   356,   357,   361,   362,   363,
     364,   365,   366,   367,   371,   375,   376,   380,   381,   382,
     383,   384,   388,   389,   390,   391,   392,   396,   397,   401,
     402,   403,   404,   405,   409,   410,   414,   415,   419,   420,
     420,   420,   420,   420,   421,   421,   421,   421,   421,   425,
     429,   430,   431,   432,   433,   434,   435,   436,   437,   438,
     439,   440,   441,   442,   443,   444,   445,   446,   447,   448,
     453,   454,   455,   456,   460,   464,   465,   466,   467,   468,
     469,   470,   471,   472,   473,   474,   475,   476,   477,   478,
     479,   480,   484,   485,   486,   487,   488,   489,   490,   491,
     492,   496,   497,   498,   499,   500,   501,   502,   503,   504,
     505,   506,   507,   508,   509,   510,   511,   512,   513,   517,
     518,   522,   523,   527,   528,   529,   530,   531,   532,   533,
     534,   535,   540,   541
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if YYDEBUG || 0
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "IDENTIFIER",
  "TYPE_NAME", "CLASS_SCOPE", "INT", "CHAR", "FLOAT", "DOUBLE", "VOID",
  "SHORT", "LONG", "SIGNED", "UNSIGNED", "STRUCT", "ENUM", "UNION",
  "CLASS", "PUBLIC", "PRIVATE", "PROTECTED", "THIS", "STATIC", "TYPEDEF",
  "AUTO", "CONST", "VOLATILE", "IF", "ELSE", "FOR", "WHILE", "DO", "UNTIL",
  "SWITCH", "CASE", "DEFAULT", "BREAK", "CONTINUE", "GOTO", "RETURN",
  "PRINTF", "SCANF", "MALLOC", "FREE", "CALLOC", "REALLOC", "FILE_KW",
  "FOPEN", "FCLOSE", "FREAD", "FWRITE", "FPRINTF", "FSCANF", "FGETS",
  "FPUTS", "FEOF", "VA_LIST", "VA_START", "VA_ARG", "VA_END", "BOOL",
  "NEW", "DELETE", "SIZEOF", "FRIEND", "INT_LITERAL", "FLOAT_LITERAL",
  "CHAR_LITERAL", "STRING_LITERAL", "BOOL_LITERAL", "ARROW", "ELLIPSIS",
  "SCOPE_RES", "INC", "DEC", "SHL", "SHR", "LE_OP", "GE_OP", "EQ_OP",
  "NE_OP", "AND_OP", "OR_OP", "PLUS_ASSIGN", "MINUS_ASSIGN", "MUL_ASSIGN",
  "DIV_ASSIGN", "MOD_ASSIGN", "AND_ASSIGN", "OR_ASSIGN", "XOR_ASSIGN",
  "SHL_ASSIGN", "SHR_ASSIGN", "'='", "'?'", "':'", "'|'", "'^'", "'&'",
  "'<'", "'>'", "'+'", "'-'", "'*'", "'/'", "'%'", "UMINUS", "ADDR",
  "DEREF", "CAST", "'!'", "'~'", "SIZEOF_TYPE", "'.'", "'('", "'['", "IFX",
  "';'", "'}'", "'{'", "','", "')'", "']'", "$accept", "program",
  "external_decl", "declaration", "declaration_specifiers",
  "type_specifier", "struct_or_class_specifier", "$@1", "$@2", "$@3",
  "$@4", "$@5", "enumerator_list", "enumerator", "builtin_prototype",
  "$@6", "$@7", "builtin_name", "inheritance_opt", "struct_decl_list",
  "$@8", "ctor_init_opt", "member_init_list", "member_init",
  "init_declarator_list_opt", "init_declarator_list", "init_declarator",
  "pointer_opt", "declarator", "direct_declarator", "initializer",
  "initializer_list", "initializer_item", "designator_list", "designator",
  "function_definition", "parameter_list_opt", "parameter_list",
  "parameter_decl", "compound_stmt", "$@9", "block_item_list_opt",
  "block_item_list", "statement", "labeled_stmt", "expr_stmt",
  "selection_stmt", "iteration_stmt", "expr_opt", "jump_stmt", "expr",
  "assignment_expr", "assign_op", "constant_expr", "binary_expr",
  "type_spec_list", "type_name", "unary_expr", "postfix_expr",
  "builtin_call", "argument_list_opt", "argument_list", "primary_expr",
  "string_lit", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-360)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-90)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -360,  2050,  -360,   -88,  -360,  -360,  -360,  -360,  -360,  -360,
    -360,  -360,  -360,  -360,    12,    16,    37,    40,  -360,  -360,
    -360,  -360,  -360,  -360,  -360,  -360,  -360,  1363,  -360,  -360,
    -360,  -360,  -360,  -360,  -107,  -360,  -360,  -102,  -360,    55,
     -70,  -360,  -360,  -360,  -360,  -360,  -360,  -360,  -360,  -360,
    -360,  -360,  -360,  -360,   160,  -360,   -53,   -35,   -85,  -360,
      56,    -9,  -360,  -360,    55,    -8,   -72,  -360,  -360,  -360,
      -5,   -16,  -360,  -360,   -90,    31,    58,  -360,  -360,  -360,
     -90,    49,    18,   787,  -360,  -360,  -360,  1133,   -64,  1705,
    -360,    55,  -360,  1193,    33,    39,  -360,  2075,  -360,  -360,
      75,   169,   209,    97,  1555,   417,  -360,  -360,   158,  -360,
     126,   128,   132,   133,   142,   154,   155,   157,   159,   168,
     170,   171,   173,   174,   176,   177,   178,   191,  2210,  1441,
    1780,  -360,  -360,  -360,  -360,  -360,  1705,  1705,  1705,  1705,
    1705,  1705,  1705,  1705,  1630,   621,  -360,  -360,  2182,   290,
     110,  -360,  -360,   204,   538,  1218,   192,   188,   194,   212,
    2131,   306,  -360,  -360,  -360,  1419,  -360,  -360,    20,  -360,
    2182,  -360,  -360,  1278,  -360,   175,   190,   193,  -360,  2075,
     341,   189,   197,  -360,  -360,  -360,  -360,   201,  -360,    77,
    -360,   -26,  -360,   310,  1705,  1705,  1705,  1705,  1705,  1705,
    1705,  1705,  1705,  1705,  1705,  1705,  1705,  1705,  1705,  1705,
    1705,  1705,    92,   198,  -360,  1630,  -360,  -360,  -360,  -360,
    -360,  -360,  -360,  -360,  -360,  2210,  -360,    89,  1927,   202,
     312,  1705,  -360,  -360,    24,  -360,   -68,  -360,  1705,  1705,
    1705,  1705,  1705,  1705,  1705,  1705,  1705,  1705,  1705,  1705,
    1705,  1705,  1705,  1705,  1705,  1705,  1705,  -360,  -360,  -360,
    -360,  -360,  -360,  -360,  -360,  -360,  -360,  -360,  1705,   331,
     343,  -360,  -360,   357,  1705,  1705,  -360,   265,   247,   250,
     251,   538,   253,   254,  1705,   275,   267,   268,   384,   983,
    -360,  -360,  1419,  -360,   270,   538,  -360,  -360,  -360,  -360,
    -360,  -360,   -86,  -360,  -360,  -360,  -360,  -360,   211,  -360,
     278,  -360,  -360,  -360,  -360,  -360,  -360,  -360,  -360,  1338,
     273,    56,  -360,   272,  1983,  -360,  1705,  -360,  1705,  -360,
    -360,   277,   276,   279,   282,   283,   284,   285,   286,   288,
     289,   291,   292,   294,   295,   296,   297,   301,   303,   304,
    1705,  1705,  1705,   305,  -360,  -360,  -360,  -360,   -15,  1705,
    -360,   302,  -360,   704,   787,  -360,     4,     4,    85,    85,
    2260,  2260,   199,  2213,   -84,  2222,  2253,  2129,    85,    85,
      -3,    -3,  -360,  -360,  -360,  -360,  -360,  -360,  -360,   308,
      47,   538,  1705,   905,  1705,   369,  1705,  1705,   316,   538,
    -360,  -360,   313,  -360,   -79,  -360,  -360,  -360,  2075,   314,
     315,   319,  -360,   317,  -360,  -360,  -360,  -360,  -360,  -360,
    -360,  -360,  -360,  -360,  -360,  -360,  -360,  -360,  -360,  -360,
    -360,  -360,  -360,  -360,  -360,  2154,  -360,   320,    52,  -360,
    1855,  -360,  -360,  -360,  -360,  -360,  1705,  -360,  -360,  -360,
     100,  1061,  1061,   107,   321,   111,   116,   538,  -360,  -360,
    -360,   322,  -360,  -360,    18,  -360,   324,  -360,  -360,  2182,
     538,  1705,  1705,   538,  1705,   538,    18,  -360,   332,  -360,
    -360,   405,   325,   327,   328,  -360,   118,  -360,  -360,   435,
      18,   538,   538,   538,   334,   338,   333,  -360,  -360,  -360,
    -360,  -360,  -360,  1705,   435,   342,  -360,  -360
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       2,     0,     1,     0,    30,    18,    19,    20,    21,    22,
      24,    25,    26,    27,     0,     0,     0,     0,    14,    16,
      17,    15,    28,    29,    23,     3,     5,    95,    10,    31,
       6,     4,     7,     8,    45,    46,    34,     0,    49,     0,
       0,    47,    38,    40,    48,    12,    13,    58,    59,    60,
      61,    62,    63,    97,    96,    11,     0,     0,    90,    91,
       0,    93,    32,    71,     0,    52,     0,    50,    36,    71,
      64,     0,    54,     9,    95,   102,     0,   100,    99,    98,
      95,   101,     0,     0,   131,   122,    71,     0,     0,     0,
      44,     0,    71,     0,     0,     0,    56,   124,    96,    92,
      93,     0,     0,     0,   124,     0,   123,   253,     0,   259,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   254,   255,   256,   262,   258,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    94,   110,   166,   199,
     205,   230,   222,   257,   133,     0,    30,     0,     0,     0,
       0,     0,    77,    35,    72,    95,    76,    42,     0,    53,
     179,   199,    51,     0,    39,     0,     0,     0,    71,   124,
      95,     0,   125,   126,   103,   104,   105,     0,   251,     0,
     106,     0,   164,     0,   249,   249,   249,   249,   249,   249,
     249,   249,   249,   249,   249,   249,   249,   249,   249,   249,
       0,   249,   217,     0,   220,     0,   215,   206,   207,   208,
     210,   211,   209,   212,   213,     0,   200,     0,    95,     0,
       0,     0,   111,   116,     0,   114,     0,   118,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   169,   170,   171,
     172,   173,   174,   175,   176,   177,   178,   168,     0,     0,
       0,   228,   229,     0,   249,     0,   263,   253,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     145,   143,    95,   137,     0,   134,   135,   138,   139,   140,
     141,   142,     0,    33,    81,    73,    74,    75,     0,    78,
       0,    43,    37,    65,    68,    66,    69,    67,    70,     0,
       0,   130,   129,     0,     0,   108,     0,   109,     0,   107,
     260,     0,   250,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     249,     0,     0,     0,   201,   261,   203,   202,   204,     0,
     121,     0,   112,     0,     0,   119,   191,   192,   189,   190,
     185,   186,   181,   180,     0,   182,   183,   184,   187,   188,
     193,   194,   195,   196,   197,   167,   226,   227,   225,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     159,   160,     0,   161,     0,   132,   136,   146,   124,    40,
      48,     0,    41,     0,    55,   128,   127,   252,   165,   231,
     232,   233,   234,   235,   236,   237,   238,   239,   240,   241,
     242,   243,   244,   245,   246,     0,   247,     0,     0,   221,
     216,   214,   120,   113,   115,   117,     0,   224,   223,   144,
       0,     0,     0,     0,     0,     0,     0,     0,   151,   163,
     162,     0,    80,    79,     0,    57,     0,   218,   219,   198,
       0,   157,   157,     0,     0,     0,     0,   150,    84,    83,
     248,   147,     0,   158,     0,   152,     0,   154,   149,     0,
       0,     0,     0,     0,     0,     0,    85,    86,    82,   148,
     156,   155,   153,   249,     0,     0,    87,    88
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -360,  -360,  -360,     3,     1,     2,  -360,  -360,  -360,  -360,
    -360,  -360,   379,   -81,  -360,  -360,  -360,   395,  -360,   -41,
    -360,  -360,  -360,   -49,  -360,  -360,   382,  -172,   -47,  -360,
     -77,  -360,   115,  -360,   238,   481,   -99,  -360,   164,   -61,
    -360,  -360,  -360,  -257,  -360,  -359,  -360,  -360,    17,  -360,
     -80,   -82,  -360,  -224,    88,  -360,  -212,    11,  -360,  -360,
    -130,   386,  -360,  -360
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,    25,   291,   292,    28,    29,    86,    63,    92,
      69,    70,    66,    67,    30,    97,   179,    56,    95,    87,
     408,   490,   496,   497,    57,    58,    59,    60,    61,    81,
     233,   234,   235,   236,   237,   166,   181,   182,   183,   293,
     154,   294,   295,   296,   297,   298,   299,   300,   482,   301,
     302,   192,   268,   169,   148,   228,   229,   149,   150,   151,
     331,   332,   152,   153
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      85,   147,    27,   353,    26,   187,   146,   361,   321,    53,
     172,    77,   446,    62,    98,    34,    35,    82,    64,    37,
      38,   106,   188,    65,   395,   191,   364,   100,    93,    55,
      32,    33,   407,   103,   452,   328,    74,   328,   406,   460,
      40,    41,   328,    43,    44,   155,   230,    90,   231,    91,
      68,   173,   175,   176,   177,   167,   358,   168,    65,    75,
     398,    76,    72,   147,   227,   333,   334,   335,   336,   337,
     338,   339,   340,   341,   342,   343,   344,   345,   346,   347,
     320,   349,    77,    73,    78,    83,    89,   172,   165,    79,
     164,    94,   471,   472,   165,   328,   164,   329,   180,    96,
     171,   254,   255,   256,   101,   180,   252,   253,   254,   255,
     256,    84,   188,   188,   188,   188,   188,   188,   188,   188,
     188,   188,   188,   188,   188,   188,   188,   188,   348,   188,
     212,   102,    36,   322,   449,   227,    39,   319,    84,   311,
     214,   216,   458,   362,   389,   363,   226,   217,   218,   219,
     220,   221,   222,   223,   224,    78,   165,    42,   164,   178,
      79,   238,   239,   309,   104,   105,   374,    55,   328,    83,
     448,    80,   184,   328,   165,   468,   164,   170,   313,   314,
     180,   269,    55,   270,   271,   272,   385,   252,   253,   254,
     255,   256,   188,   315,   316,   390,   317,   318,   326,   327,
     477,    47,    48,    49,    50,    51,    52,   350,   351,   404,
     328,   355,   185,   481,   409,   410,   485,   226,   487,   186,
     437,   328,   470,   466,   273,   274,   275,   354,   328,   473,
     357,   193,   328,   475,   499,   500,   501,   328,   476,   328,
     494,   194,   171,   195,   417,   100,   418,   196,   197,   171,
     171,   171,   171,   171,   171,   171,   171,   198,   171,   171,
     171,   171,   171,   171,   171,   171,   171,   171,   188,   199,
     200,   438,   201,   276,   202,   238,   239,   240,   241,   242,
     243,   147,   147,   203,   305,   204,   205,   445,   206,   207,
     306,   208,   209,   210,    55,   171,   247,   248,   249,   250,
     251,   252,   253,   254,   255,   256,   211,   304,   307,   461,
     310,   323,   450,   330,   453,   360,   455,   456,   324,   170,
     165,   352,   164,   325,   359,   180,   366,   367,   368,   369,
     370,   371,   372,   373,   386,   375,   376,   377,   378,   379,
     380,   381,   382,   383,   384,     4,   387,     5,     6,     7,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
     388,   391,   392,   439,    45,   393,   394,    46,   396,   397,
     441,   399,   170,   505,   257,   258,   259,   260,   261,   262,
     263,   264,   265,   266,   267,   400,   401,   402,    22,   405,
     414,   483,   483,   411,   486,   413,   451,   326,    23,   419,
     454,   420,    24,   479,   421,   422,   423,   424,   425,   180,
     426,   427,   457,   428,   429,   488,   430,   431,   432,   433,
     107,   188,   108,   434,   435,   442,   436,   440,   489,   498,
     447,   459,   462,   463,   491,   465,   474,   226,   495,   109,
      53,   464,   467,    88,   478,    98,   480,   492,   328,    71,
     493,   441,   502,   503,   504,   506,    99,   171,   110,   111,
     112,   113,   114,   115,   507,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   365,   125,   126,   127,   444,   128,
     129,   130,    31,   131,   132,   133,   134,   135,   416,   484,
     189,   136,   137,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   138,     0,     0,   139,
     140,   141,     0,     0,     0,     0,     0,     0,   142,   143,
       0,     0,   144,     0,   469,     0,     0,     0,     0,     0,
     190,   277,     4,   108,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,     0,     0,     0,
     109,    18,    19,    20,    21,     0,   278,     0,   279,   280,
     281,   282,   283,   284,   285,   286,   287,   288,   289,   110,
     111,   112,   113,   114,   115,    22,   116,   117,   118,   119,
     120,   121,   122,   123,   124,    23,   125,   126,   127,    24,
     128,   129,   130,     0,   131,   132,   133,   134,   135,     0,
       0,     0,   136,   137,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   107,     0,   108,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   138,     0,     0,
     139,   140,   141,   109,     0,     0,     0,     0,     0,   142,
     143,     0,     0,   144,     0,     0,   290,     0,    84,     0,
       0,     0,   110,   111,   112,   113,   114,   115,     0,   116,
     117,   118,   119,   120,   121,   122,   123,   124,     0,   125,
     126,   127,     0,   128,   129,   130,     0,   131,   132,   133,
     134,   135,     0,     0,     0,   136,   137,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   107,     0,   108,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     138,     0,     0,   139,   140,   141,   109,     0,     0,     0,
       0,     0,   142,   143,     0,   230,   144,   231,     0,     0,
     232,   145,     0,     0,     0,   110,   111,   112,   113,   114,
     115,     0,   116,   117,   118,   119,   120,   121,   122,   123,
     124,     0,   125,   126,   127,     0,   128,   129,   130,     0,
     131,   132,   133,   134,   135,     0,     0,     0,   136,   137,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     107,     0,   108,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   138,     0,     0,   139,   140,   141,   109,
       0,     0,     0,     0,     0,   142,   143,     0,   230,   144,
     231,     0,     0,   443,   145,     0,     0,     0,   110,   111,
     112,   113,   114,   115,     0,   116,   117,   118,   119,   120,
     121,   122,   123,   124,     0,   125,   126,   127,     0,   128,
     129,   130,     0,   131,   132,   133,   134,   135,     0,     0,
       0,   136,   137,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   138,     0,     0,   139,
     140,   141,     0,     0,     0,     0,     0,     0,   142,   143,
       0,     0,   144,     0,     0,     0,     0,   145,   107,     4,
     108,     5,     6,     7,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,     0,     0,     0,   109,    18,    19,
      20,    21,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   110,   111,   112,   113,
     114,   115,    22,   116,   117,   118,   119,   120,   121,   122,
     123,   124,    23,   125,   126,   127,    24,   128,   129,   130,
       0,   131,   132,   133,   134,   135,     0,     0,     0,   136,
     137,     0,     0,     0,     0,     0,   107,     0,   108,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   138,   109,     0,   139,   140,   141,
       0,     0,     0,     0,     0,     0,   142,   143,     0,     0,
     144,     0,     0,   290,   110,   111,   112,   113,   114,   115,
       0,   116,   117,   118,   119,   120,   121,   122,   123,   124,
       0,   125,   126,   127,     0,   128,   129,   130,     0,   131,
     132,   133,   134,   135,     0,     0,     0,   136,   137,     0,
       0,     0,     0,     0,   107,     0,   108,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   138,   109,     0,   139,   140,   141,     0,     0,
       0,     0,     0,     0,   142,   143,     0,     0,   144,     0,
       0,   403,   110,   111,   112,   113,   114,   115,     0,   116,
     117,   118,   119,   120,   121,   122,   123,   124,     0,   125,
     126,   127,     0,   128,   129,   130,     0,   131,   132,   133,
     134,   135,     0,     0,     0,   136,   137,   156,     0,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,   157,   158,   159,     0,    18,    19,    20,    21,
     138,     0,     0,   139,   140,   141,     0,     0,     0,     0,
       0,     0,   142,   143,     0,     0,   144,     0,     0,   290,
      22,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      23,     0,     0,     0,    24,     0,     0,   156,   160,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,   157,   158,   159,     0,    18,    19,    20,    21,
       0,     0,   156,     0,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,   157,   158,   159,
      22,    18,    19,    20,    21,   161,     0,     0,     0,     0,
      23,   162,   163,     0,    24,     0,     0,     0,   160,     0,
       0,     0,     0,     0,     0,    22,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    23,     0,     0,     0,    24,
       0,     0,   156,   160,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,   157,   158,   159,
       0,    18,    19,    20,    21,   161,     0,     0,     0,     0,
       0,   162,   174,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    22,     0,     0,     0,     0,
     161,     0,     0,     0,     0,    23,   162,   303,     0,    24,
       0,     0,   156,   160,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,   157,   158,   159,
       0,    18,    19,    20,    21,     0,     0,     4,     0,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,     0,     0,     0,    22,    45,     0,     0,    46,
     161,     0,     0,     0,     0,    23,   162,   312,     0,    24,
       0,     0,     0,   160,    47,    48,    49,    50,    51,    52,
      22,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      23,     0,     0,     4,    24,     5,     6,     7,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,     0,     0,
       0,     0,    45,     0,   107,    46,   108,     0,     0,     0,
     161,     0,     0,     0,     0,     0,   162,   412,     0,     0,
       0,     0,    53,   109,     0,     0,    22,    54,     0,     0,
       0,     0,     0,     0,     0,     0,    23,     0,     0,     0,
      24,   -89,   110,   111,   112,   113,   114,   115,     0,   116,
     117,   118,   119,   120,   121,   122,   123,   124,     0,   125,
     126,   127,     0,   128,   129,   130,     0,   131,   132,   133,
     134,   135,     0,     0,     0,   136,   137,     0,    53,     0,
       0,     0,     0,    98,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   -89,     0,     0,
     138,     0,     0,   139,   140,   141,     0,     0,     0,     0,
       0,     0,   142,   143,     0,     0,   144,   213,   107,     4,
     108,     5,     6,     7,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,     0,     0,     0,   109,    18,    19,
      20,    21,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   110,   111,   112,   113,
     114,   115,    22,   116,   117,   118,   119,   120,   121,   122,
     123,   124,    23,   125,   126,   127,    24,   128,   129,   130,
       0,   131,   132,   133,   134,   135,     0,     0,     0,   136,
     137,     0,     0,   107,     4,   108,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,     0,
       0,     0,   109,     0,   138,     0,   225,   139,   140,   141,
       0,     0,     0,     0,     0,     0,   142,   143,     0,     0,
     144,   110,   111,   112,   113,   114,   115,    22,   116,   117,
     118,   119,   120,   121,   122,   123,   124,    23,   125,   126,
     127,    24,   128,   129,   130,     0,   131,   132,   133,   134,
     135,     0,     0,     0,   136,   137,     0,     0,   107,     0,
     108,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   109,     0,   138,
       0,     0,   139,   140,   141,     0,     0,     0,     0,     0,
       0,   142,   143,     0,     0,   144,   110,   111,   112,   113,
     114,   115,     0,   116,   117,   118,   119,   120,   121,   122,
     123,   124,     0,   125,   126,   127,     0,   128,   129,   130,
       0,   131,   132,   133,   134,   135,     0,     0,     0,   136,
     137,     0,     0,   107,     0,   108,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   109,     0,   138,     0,     0,   139,   140,   141,
       0,     0,     0,     0,     0,     0,   142,   143,     0,     0,
     144,   110,   111,   112,   113,   114,   115,     0,   116,   117,
     118,   119,   120,   121,   122,   123,   124,     0,   125,   126,
     127,     0,   128,   129,   130,     0,   131,   132,   133,   134,
     135,     0,     0,     0,   136,   137,     0,     0,   107,     0,
     108,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   109,     0,   138,
       0,     0,   139,   140,   141,     0,     0,     0,     0,     0,
       0,   142,   143,     0,     0,   215,   110,   111,   112,   113,
     114,   115,     0,   116,   117,   118,   119,   120,   121,   122,
     123,   124,     0,   125,   126,   127,     0,   128,   129,   130,
       0,   131,   132,   133,   134,   135,     0,     0,     0,   136,
     137,     4,     0,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,     0,     0,     0,     0,
       0,     0,     0,   356,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   142,   143,     0,     0,
     144,     0,     0,     0,    22,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    23,     0,     0,     4,    24,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,     0,     0,     0,     0,    18,    19,    20,    21,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    53,     0,     0,     0,
      22,    98,     0,     0,     0,     0,     0,     0,     0,     0,
      23,     0,     0,     0,    24,     0,     0,     0,     0,     0,
       2,     3,     0,     0,     4,   415,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,     0,
       0,     0,     0,    18,    19,    20,    21,     0,     0,     4,
       0,     5,     6,     7,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,     0,     0,     0,    22,    18,    19,
      20,    21,     0,     0,     0,     0,     0,    23,     0,     0,
       0,    24,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    22,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    23,     0,     0,     4,    24,     5,     6,     7,
       8,     9,    10,    11,    12,    13,    14,    15,    16,   308,
       0,     0,     0,     0,    18,    19,    20,    21,     4,     0,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,     0,     0,     0,     0,     0,    22,     0,
     225,     0,     0,     0,     0,     0,     0,     0,    23,     0,
       0,     0,    24,     0,     0,     0,     0,     0,     0,     0,
       0,    22,     0,     0,     0,   238,   239,   240,   241,   242,
     243,    23,     0,     0,     4,    24,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,   250,
     251,   252,   253,   254,   255,   256,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    22,   238,   239,
     240,   241,   242,   243,   244,   245,     0,    23,     0,     0,
       0,    24,     0,     0,     0,     0,     0,   246,     0,   247,
     248,   249,   250,   251,   252,   253,   254,   255,   256,   238,
     239,   240,   241,   242,   243,   244,     0,     0,   238,   239,
     240,   241,   242,   243,     0,     0,     0,     0,     0,     0,
     247,   248,   249,   250,   251,   252,   253,   254,   255,   256,
     248,   249,   250,   251,   252,   253,   254,   255,   256,   238,
     239,   240,   241,   242,   243,     0,   238,   239,   240,   241,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   249,   250,   251,   252,   253,   254,   255,   256,
     250,   251,   252,   253,   254,   255,   256
};

static const yytype_int16 yycheck[] =
{
      61,    83,     1,   215,     1,   104,    83,   231,   180,    99,
      91,    26,    96,   120,   104,     3,     4,    26,   120,     3,
       4,    82,   104,     3,   281,   105,    94,    74,    69,    27,
     118,   119,   118,    80,   393,   121,   121,   121,   295,   118,
       3,     4,   121,     3,     4,    86,   114,   119,   116,   121,
     120,    92,    19,    20,    21,   119,   228,   121,     3,     3,
     284,     5,   115,   145,   144,   195,   196,   197,   198,   199,
     200,   201,   202,   203,   204,   205,   206,   207,   208,   209,
     179,   211,    26,   118,    99,    94,    94,   168,    87,   104,
      87,    96,   451,   452,    93,   121,    93,   123,    97,   115,
      89,   104,   105,   106,    73,   104,   102,   103,   104,   105,
     106,   120,   194,   195,   196,   197,   198,   199,   200,   201,
     202,   203,   204,   205,   206,   207,   208,   209,   210,   211,
     128,    73,   120,   180,   391,   215,   120,   178,   120,   119,
     129,   130,   399,   119,   274,   121,   144,   136,   137,   138,
     139,   140,   141,   142,   143,    99,   155,   120,   155,   120,
     104,    76,    77,   160,   115,   116,   246,   165,   121,    94,
     123,   115,     3,   121,   173,   123,   173,    89,     3,     4,
     179,    71,   180,    73,    74,    75,   268,   102,   103,   104,
     105,   106,   274,     3,     4,   275,     3,     4,   121,   122,
     457,    41,    42,    43,    44,    45,    46,   115,   116,   289,
     121,   122,     3,   470,     3,     4,   473,   215,   475,   122,
     350,   121,   122,   435,   114,   115,   116,   225,   121,   122,
     228,    73,   121,   122,   491,   492,   493,   121,   122,   121,
     122,   115,   231,   115,   326,   292,   328,   115,   115,   238,
     239,   240,   241,   242,   243,   244,   245,   115,   247,   248,
     249,   250,   251,   252,   253,   254,   255,   256,   350,   115,
     115,   351,   115,    69,   115,    76,    77,    78,    79,    80,
      81,   363,   364,   115,    96,   115,   115,   364,   115,   115,
      96,   115,   115,   115,   292,   284,    97,    98,    99,   100,
     101,   102,   103,   104,   105,   106,   115,   115,    96,   408,
       4,   122,   392,     3,   394,     3,   396,   397,   121,   231,
     319,   123,   319,   122,   122,   324,   238,   239,   240,   241,
     242,   243,   244,   245,     3,   247,   248,   249,   250,   251,
     252,   253,   254,   255,   256,     4,     3,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
       3,    96,   115,   352,    23,   115,   115,    26,   115,   115,
     359,    96,   284,   503,    84,    85,    86,    87,    88,    89,
      90,    91,    92,    93,    94,   118,   118,     3,    47,   119,
     118,   471,   472,   115,   474,   122,   393,   121,    57,   122,
      31,   122,    61,   464,   122,   122,   122,   122,   122,   408,
     122,   122,    96,   122,   122,   476,   122,   122,   122,   122,
       3,   503,     5,   122,   121,   123,   122,   122,    96,   490,
     122,   118,   118,   118,    29,   118,   115,   435,     3,    22,
      99,   122,   122,    64,   122,   104,   122,   122,   121,    54,
     122,   440,   118,   115,   121,   504,    74,   446,    41,    42,
      43,    44,    45,    46,   122,    48,    49,    50,    51,    52,
      53,    54,    55,    56,   236,    58,    59,    60,   363,    62,
      63,    64,     1,    66,    67,    68,    69,    70,   324,   472,
     104,    74,    75,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    99,    -1,    -1,   102,
     103,   104,    -1,    -1,    -1,    -1,    -1,    -1,   111,   112,
      -1,    -1,   115,    -1,   446,    -1,    -1,    -1,    -1,    -1,
     123,     3,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    -1,    -1,    -1,
      22,    23,    24,    25,    26,    -1,    28,    -1,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    55,    56,    57,    58,    59,    60,    61,
      62,    63,    64,    -1,    66,    67,    68,    69,    70,    -1,
      -1,    -1,    74,    75,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,     3,    -1,     5,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    99,    -1,    -1,
     102,   103,   104,    22,    -1,    -1,    -1,    -1,    -1,   111,
     112,    -1,    -1,   115,    -1,    -1,   118,    -1,   120,    -1,
      -1,    -1,    41,    42,    43,    44,    45,    46,    -1,    48,
      49,    50,    51,    52,    53,    54,    55,    56,    -1,    58,
      59,    60,    -1,    62,    63,    64,    -1,    66,    67,    68,
      69,    70,    -1,    -1,    -1,    74,    75,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,     3,    -1,     5,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      99,    -1,    -1,   102,   103,   104,    22,    -1,    -1,    -1,
      -1,    -1,   111,   112,    -1,   114,   115,   116,    -1,    -1,
     119,   120,    -1,    -1,    -1,    41,    42,    43,    44,    45,
      46,    -1,    48,    49,    50,    51,    52,    53,    54,    55,
      56,    -1,    58,    59,    60,    -1,    62,    63,    64,    -1,
      66,    67,    68,    69,    70,    -1,    -1,    -1,    74,    75,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
       3,    -1,     5,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    99,    -1,    -1,   102,   103,   104,    22,
      -1,    -1,    -1,    -1,    -1,   111,   112,    -1,   114,   115,
     116,    -1,    -1,   119,   120,    -1,    -1,    -1,    41,    42,
      43,    44,    45,    46,    -1,    48,    49,    50,    51,    52,
      53,    54,    55,    56,    -1,    58,    59,    60,    -1,    62,
      63,    64,    -1,    66,    67,    68,    69,    70,    -1,    -1,
      -1,    74,    75,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    99,    -1,    -1,   102,
     103,   104,    -1,    -1,    -1,    -1,    -1,    -1,   111,   112,
      -1,    -1,   115,    -1,    -1,    -1,    -1,   120,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    -1,    -1,    22,    23,    24,
      25,    26,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      -1,    66,    67,    68,    69,    70,    -1,    -1,    -1,    74,
      75,    -1,    -1,    -1,    -1,    -1,     3,    -1,     5,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    99,    22,    -1,   102,   103,   104,
      -1,    -1,    -1,    -1,    -1,    -1,   111,   112,    -1,    -1,
     115,    -1,    -1,   118,    41,    42,    43,    44,    45,    46,
      -1,    48,    49,    50,    51,    52,    53,    54,    55,    56,
      -1,    58,    59,    60,    -1,    62,    63,    64,    -1,    66,
      67,    68,    69,    70,    -1,    -1,    -1,    74,    75,    -1,
      -1,    -1,    -1,    -1,     3,    -1,     5,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    99,    22,    -1,   102,   103,   104,    -1,    -1,
      -1,    -1,    -1,    -1,   111,   112,    -1,    -1,   115,    -1,
      -1,   118,    41,    42,    43,    44,    45,    46,    -1,    48,
      49,    50,    51,    52,    53,    54,    55,    56,    -1,    58,
      59,    60,    -1,    62,    63,    64,    -1,    66,    67,    68,
      69,    70,    -1,    -1,    -1,    74,    75,     4,    -1,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    -1,    23,    24,    25,    26,
      99,    -1,    -1,   102,   103,   104,    -1,    -1,    -1,    -1,
      -1,    -1,   111,   112,    -1,    -1,   115,    -1,    -1,   118,
      47,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      57,    -1,    -1,    -1,    61,    -1,    -1,     4,    65,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    -1,    23,    24,    25,    26,
      -1,    -1,     4,    -1,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      47,    23,    24,    25,    26,   112,    -1,    -1,    -1,    -1,
      57,   118,   119,    -1,    61,    -1,    -1,    -1,    65,    -1,
      -1,    -1,    -1,    -1,    -1,    47,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    57,    -1,    -1,    -1,    61,
      -1,    -1,     4,    65,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      -1,    23,    24,    25,    26,   112,    -1,    -1,    -1,    -1,
      -1,   118,   119,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    47,    -1,    -1,    -1,    -1,
     112,    -1,    -1,    -1,    -1,    57,   118,   119,    -1,    61,
      -1,    -1,     4,    65,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      -1,    23,    24,    25,    26,    -1,    -1,     4,    -1,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,    -1,    -1,    47,    23,    -1,    -1,    26,
     112,    -1,    -1,    -1,    -1,    57,   118,   119,    -1,    61,
      -1,    -1,    -1,    65,    41,    42,    43,    44,    45,    46,
      47,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      57,    -1,    -1,     4,    61,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    -1,
      -1,    -1,    23,    -1,     3,    26,     5,    -1,    -1,    -1,
     112,    -1,    -1,    -1,    -1,    -1,   118,   119,    -1,    -1,
      -1,    -1,    99,    22,    -1,    -1,    47,   104,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    57,    -1,    -1,    -1,
      61,   118,    41,    42,    43,    44,    45,    46,    -1,    48,
      49,    50,    51,    52,    53,    54,    55,    56,    -1,    58,
      59,    60,    -1,    62,    63,    64,    -1,    66,    67,    68,
      69,    70,    -1,    -1,    -1,    74,    75,    -1,    99,    -1,
      -1,    -1,    -1,   104,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   118,    -1,    -1,
      99,    -1,    -1,   102,   103,   104,    -1,    -1,    -1,    -1,
      -1,    -1,   111,   112,    -1,    -1,   115,   116,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    -1,    -1,    22,    23,    24,
      25,    26,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      -1,    66,    67,    68,    69,    70,    -1,    -1,    -1,    74,
      75,    -1,    -1,     3,     4,     5,     6,     7,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    -1,
      -1,    -1,    22,    -1,    99,    -1,    26,   102,   103,   104,
      -1,    -1,    -1,    -1,    -1,    -1,   111,   112,    -1,    -1,
     115,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    54,    55,    56,    57,    58,    59,
      60,    61,    62,    63,    64,    -1,    66,    67,    68,    69,
      70,    -1,    -1,    -1,    74,    75,    -1,    -1,     3,    -1,
       5,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    22,    -1,    99,
      -1,    -1,   102,   103,   104,    -1,    -1,    -1,    -1,    -1,
      -1,   111,   112,    -1,    -1,   115,    41,    42,    43,    44,
      45,    46,    -1,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    -1,    58,    59,    60,    -1,    62,    63,    64,
      -1,    66,    67,    68,    69,    70,    -1,    -1,    -1,    74,
      75,    -1,    -1,     3,    -1,     5,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    22,    -1,    99,    -1,    -1,   102,   103,   104,
      -1,    -1,    -1,    -1,    -1,    -1,   111,   112,    -1,    -1,
     115,    41,    42,    43,    44,    45,    46,    -1,    48,    49,
      50,    51,    52,    53,    54,    55,    56,    -1,    58,    59,
      60,    -1,    62,    63,    64,    -1,    66,    67,    68,    69,
      70,    -1,    -1,    -1,    74,    75,    -1,    -1,     3,    -1,
       5,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    22,    -1,    99,
      -1,    -1,   102,   103,   104,    -1,    -1,    -1,    -1,    -1,
      -1,   111,   112,    -1,    -1,   115,    41,    42,    43,    44,
      45,    46,    -1,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    -1,    58,    59,    60,    -1,    62,    63,    64,
      -1,    66,    67,    68,    69,    70,    -1,    -1,    -1,    74,
      75,     4,    -1,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    26,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   111,   112,    -1,    -1,
     115,    -1,    -1,    -1,    47,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    57,    -1,    -1,     4,    61,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,    -1,    -1,    -1,    23,    24,    25,    26,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    99,    -1,    -1,    -1,
      47,   104,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      57,    -1,    -1,    -1,    61,    -1,    -1,    -1,    -1,    -1,
       0,     1,    -1,    -1,     4,    72,     6,     7,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    -1,
      -1,    -1,    -1,    23,    24,    25,    26,    -1,    -1,     4,
      -1,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    -1,    -1,    47,    23,    24,
      25,    26,    -1,    -1,    -1,    -1,    -1,    57,    -1,    -1,
      -1,    61,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    47,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    57,    -1,    -1,     4,    61,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    -1,    -1,    -1,    23,    24,    25,    26,     4,    -1,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    -1,    -1,    -1,    -1,    -1,    47,    -1,
      26,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    57,    -1,
      -1,    -1,    61,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    47,    -1,    -1,    -1,    76,    77,    78,    79,    80,
      81,    57,    -1,    -1,     4,    61,     6,     7,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,   100,
     101,   102,   103,   104,   105,   106,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    47,    76,    77,
      78,    79,    80,    81,    82,    83,    -1,    57,    -1,    -1,
      -1,    61,    -1,    -1,    -1,    -1,    -1,    95,    -1,    97,
      98,    99,   100,   101,   102,   103,   104,   105,   106,    76,
      77,    78,    79,    80,    81,    82,    -1,    -1,    76,    77,
      78,    79,    80,    81,    -1,    -1,    -1,    -1,    -1,    -1,
      97,    98,    99,   100,   101,   102,   103,   104,   105,   106,
      98,    99,   100,   101,   102,   103,   104,   105,   106,    76,
      77,    78,    79,    80,    81,    -1,    76,    77,    78,    79,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    99,   100,   101,   102,   103,   104,   105,   106,
     100,   101,   102,   103,   104,   105,   106
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,   125,     0,     1,     4,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    23,    24,
      25,    26,    47,    57,    61,   126,   127,   128,   129,   130,
     138,   159,   118,   119,     3,     4,   120,     3,     4,   120,
       3,     4,   120,     3,     4,    23,    26,    41,    42,    43,
      44,    45,    46,    99,   104,   129,   141,   148,   149,   150,
     151,   152,   120,   132,   120,     3,   136,   137,   120,   134,
     135,   141,   115,   118,   121,     3,     5,    26,    99,   104,
     115,   153,    26,    94,   120,   163,   131,   143,   136,    94,
     119,   121,   133,   143,    96,   142,   115,   139,   104,   150,
     152,    73,    73,   152,   115,   116,   163,     3,     5,    22,
      41,    42,    43,    44,    45,    46,    48,    49,    50,    51,
      52,    53,    54,    55,    56,    58,    59,    60,    62,    63,
      64,    66,    67,    68,    69,    70,    74,    75,    99,   102,
     103,   104,   111,   112,   115,   120,   154,   175,   178,   181,
     182,   183,   186,   187,   164,   143,     4,    19,    20,    21,
      65,   112,   118,   119,   127,   128,   159,   119,   121,   177,
     178,   181,   137,   143,   119,    19,    20,    21,   120,   140,
     128,   160,   161,   162,     3,     3,   122,   160,   175,   185,
     123,   174,   175,    73,   115,   115,   115,   115,   115,   115,
     115,   115,   115,   115,   115,   115,   115,   115,   115,   115,
     115,   115,   129,   116,   181,   115,   181,   181,   181,   181,
     181,   181,   181,   181,   181,    26,   129,   174,   179,   180,
     114,   116,   119,   154,   155,   156,   157,   158,    76,    77,
      78,    79,    80,    81,    82,    83,    95,    97,    98,    99,
     100,   101,   102,   103,   104,   105,   106,    84,    85,    86,
      87,    88,    89,    90,    91,    92,    93,    94,   176,    71,
      73,    74,    75,   114,   115,   116,    69,     3,    28,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
     118,   127,   128,   163,   165,   166,   167,   168,   169,   170,
     171,   173,   174,   119,   115,    96,    96,    96,    18,   127,
       4,   119,   119,     3,     4,     3,     4,     3,     4,   143,
     160,   151,   152,   122,   121,   122,   121,   122,   121,   123,
       3,   184,   185,   184,   184,   184,   184,   184,   184,   184,
     184,   184,   184,   184,   184,   184,   184,   184,   175,   184,
     115,   116,   123,   180,   129,   122,    26,   129,   151,   122,
       3,   177,   119,   121,    94,   158,   178,   178,   178,   178,
     178,   178,   178,   178,   174,   178,   178,   178,   178,   178,
     178,   178,   178,   178,   178,   175,     3,     3,     3,   184,
     174,    96,   115,   115,   115,   167,   115,   115,   177,    96,
     118,   118,     3,   118,   174,   119,   167,   118,   144,     3,
       4,   115,   119,   122,   118,    72,   162,   175,   175,   122,
     122,   122,   122,   122,   122,   122,   122,   122,   122,   122,
     122,   122,   122,   122,   122,   121,   122,   184,   174,   181,
     122,   181,   123,   119,   156,   154,    96,   122,   123,   167,
     174,   127,   169,   174,    31,   174,   174,    96,   167,   118,
     118,   160,   118,   118,   122,   118,   180,   122,   123,   178,
     122,   169,   169,   122,   115,   122,   122,   167,   122,   163,
     122,   167,   172,   174,   172,   167,   174,   167,   163,    96,
     145,    29,   122,   122,   122,     3,   146,   147,   163,   167,
     167,   167,   118,   115,   121,   184,   147,   122
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   124,   125,   125,   126,   126,   126,   126,   126,   127,
     128,   128,   128,   128,   128,   128,   128,   128,   129,   129,
     129,   129,   129,   129,   129,   129,   129,   129,   129,   129,
     129,   129,   131,   130,   132,   130,   133,   130,   134,   130,
     135,   130,   130,   130,   130,   130,   130,   130,   130,   130,
     136,   136,   137,   137,   139,   138,   140,   138,   141,   141,
     141,   141,   141,   141,   142,   142,   142,   142,   142,   142,
     142,   143,   143,   143,   143,   143,   143,   143,   143,   143,
     143,   144,   143,   143,   145,   145,   146,   146,   147,   148,
     148,   149,   149,   150,   150,   151,   151,   151,   151,   151,
     151,   152,   153,   153,   153,   153,   153,   153,   153,   153,
     154,   154,   154,   154,   155,   155,   156,   156,   157,   157,
     158,   158,   159,   159,   160,   160,   161,   161,   161,   162,
     162,   164,   163,   165,   165,   166,   166,   167,   167,   167,
     167,   167,   167,   167,   168,   169,   169,   170,   170,   170,
     170,   170,   171,   171,   171,   171,   171,   172,   172,   173,
     173,   173,   173,   173,   174,   174,   175,   175,   176,   176,
     176,   176,   176,   176,   176,   176,   176,   176,   176,   177,
     178,   178,   178,   178,   178,   178,   178,   178,   178,   178,
     178,   178,   178,   178,   178,   178,   178,   178,   178,   178,
     179,   179,   179,   179,   180,   181,   181,   181,   181,   181,
     181,   181,   181,   181,   181,   181,   181,   181,   181,   181,
     181,   181,   182,   182,   182,   182,   182,   182,   182,   182,
     182,   183,   183,   183,   183,   183,   183,   183,   183,   183,
     183,   183,   183,   183,   183,   183,   183,   183,   183,   184,
     184,   185,   185,   186,   186,   186,   186,   186,   186,   186,
     186,   186,   187,   187
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     0,     2,     1,     1,     1,     2,     2,     3,
       1,     2,     2,     2,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     0,     6,     0,     5,     0,     6,     0,     5,
       0,     7,     5,     6,     4,     2,     2,     2,     2,     2,
       1,     3,     1,     3,     0,     7,     0,     8,     1,     1,
       1,     1,     1,     1,     0,     3,     3,     3,     3,     3,
       3,     0,     2,     3,     3,     3,     2,     2,     3,     5,
       5,     0,     8,     6,     0,     2,     1,     3,     4,     0,
       1,     1,     3,     1,     3,     0,     1,     1,     2,     2,
       2,     2,     1,     3,     3,     3,     3,     4,     4,     4,
       1,     2,     3,     4,     1,     3,     1,     3,     1,     2,
       3,     2,     3,     4,     0,     1,     1,     3,     3,     2,
       2,     0,     4,     0,     1,     1,     2,     1,     1,     1,
       1,     1,     1,     1,     3,     1,     2,     5,     7,     5,
       4,     3,     5,     7,     5,     7,     7,     0,     1,     2,
       2,     2,     3,     3,     1,     3,     1,     3,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     5,     1,
       1,     2,     2,     2,     2,     1,     2,     2,     2,     2,
       2,     2,     2,     2,     4,     2,     4,     2,     5,     5,
       2,     4,     1,     4,     4,     3,     3,     3,     2,     2,
       1,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     6,     0,
       1,     1,     3,     1,     1,     1,     1,     1,     1,     1,
       3,     3,     1,     2
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)]);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif






/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep)
{
  YY_USE (yyvaluep);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* program: %empty  */
#line 116 "src/parser.y"
                             { (yyval.node) = mk("program"); g_root = (yyval.node); }
#line 2037 "src/generated/parser.tab.cpp"
    break;

  case 3: /* program: program external_decl  */
#line 117 "src/parser.y"
                             { (yyval.node) = (yyvsp[-1].node)->add((yyvsp[0].node)); g_root = (yyval.node); }
#line 2043 "src/generated/parser.tab.cpp"
    break;

  case 4: /* external_decl: function_definition  */
#line 121 "src/parser.y"
                          { (yyval.node) = (yyvsp[0].node); }
#line 2049 "src/generated/parser.tab.cpp"
    break;

  case 5: /* external_decl: declaration  */
#line 122 "src/parser.y"
                          { (yyval.node) = (yyvsp[0].node); }
#line 2055 "src/generated/parser.tab.cpp"
    break;

  case 6: /* external_decl: builtin_prototype  */
#line 123 "src/parser.y"
                          { (yyval.node) = nullptr; }
#line 2061 "src/generated/parser.tab.cpp"
    break;

  case 7: /* external_decl: error ';'  */
#line 124 "src/parser.y"
                { yyerrok; (yyval.node) = nullptr; }
#line 2067 "src/generated/parser.tab.cpp"
    break;

  case 8: /* external_decl: error '}'  */
#line 125 "src/parser.y"
                { yyerrok; (yyval.node) = nullptr; }
#line 2073 "src/generated/parser.tab.cpp"
    break;

  case 9: /* declaration: declaration_specifiers init_declarator_list_opt ';'  */
#line 129 "src/parser.y"
                                                          {
          registerTypedefs((yyvsp[-2].node), (yyvsp[-1].node));
          (yyval.node) = mk("decl", "", {(yyvsp[-2].node), (yyvsp[-1].node)});
      }
#line 2082 "src/generated/parser.tab.cpp"
    break;

  case 10: /* declaration_specifiers: type_specifier  */
#line 136 "src/parser.y"
                                             { (yyval.node) = mk("spec", (yyvsp[0].node)->val); for (Node* k : (yyvsp[0].node)->kids) (yyval.node)->add(k); }
#line 2088 "src/generated/parser.tab.cpp"
    break;

  case 11: /* declaration_specifiers: declaration_specifiers type_specifier  */
#line 137 "src/parser.y"
                                             { (yyval.node) = mergeSpec((yyvsp[-1].node), (yyvsp[0].node)); }
#line 2094 "src/generated/parser.tab.cpp"
    break;

  case 12: /* declaration_specifiers: declaration_specifiers STATIC  */
#line 138 "src/parser.y"
                                             { (yyval.node) = (yyvsp[-1].node)->add(mk("flag", "static")); }
#line 2100 "src/generated/parser.tab.cpp"
    break;

  case 13: /* declaration_specifiers: declaration_specifiers CONST  */
#line 139 "src/parser.y"
                                             { (yyval.node) = (yyvsp[-1].node)->add(mk("flag", "const")); }
#line 2106 "src/generated/parser.tab.cpp"
    break;

  case 14: /* declaration_specifiers: STATIC  */
#line 140 "src/parser.y"
                                             { (yyval.node) = mk("spec", "", {mk("flag", "static")}); }
#line 2112 "src/generated/parser.tab.cpp"
    break;

  case 15: /* declaration_specifiers: CONST  */
#line 141 "src/parser.y"
                                             { (yyval.node) = mk("spec", "", {mk("flag", "const")}); }
#line 2118 "src/generated/parser.tab.cpp"
    break;

  case 16: /* declaration_specifiers: TYPEDEF  */
#line 142 "src/parser.y"
                                             { (yyval.node) = mk("spec", "", {mk("flag", "typedef")}); }
#line 2124 "src/generated/parser.tab.cpp"
    break;

  case 17: /* declaration_specifiers: AUTO  */
#line 143 "src/parser.y"
                                             { (yyval.node) = mk("spec", "auto"); }
#line 2130 "src/generated/parser.tab.cpp"
    break;

  case 18: /* type_specifier: INT  */
#line 147 "src/parser.y"
               { (yyval.node) = mk("ts", "int"); }
#line 2136 "src/generated/parser.tab.cpp"
    break;

  case 19: /* type_specifier: CHAR  */
#line 148 "src/parser.y"
               { (yyval.node) = mk("ts", "char"); }
#line 2142 "src/generated/parser.tab.cpp"
    break;

  case 20: /* type_specifier: FLOAT  */
#line 149 "src/parser.y"
               { (yyval.node) = mk("ts", "float"); }
#line 2148 "src/generated/parser.tab.cpp"
    break;

  case 21: /* type_specifier: DOUBLE  */
#line 150 "src/parser.y"
               { (yyval.node) = mk("ts", "double"); }
#line 2154 "src/generated/parser.tab.cpp"
    break;

  case 22: /* type_specifier: VOID  */
#line 151 "src/parser.y"
               { (yyval.node) = mk("ts", "void"); }
#line 2160 "src/generated/parser.tab.cpp"
    break;

  case 23: /* type_specifier: BOOL  */
#line 152 "src/parser.y"
               { (yyval.node) = mk("ts", "bool"); }
#line 2166 "src/generated/parser.tab.cpp"
    break;

  case 24: /* type_specifier: SHORT  */
#line 153 "src/parser.y"
               { (yyval.node) = mk("ts", "short"); }
#line 2172 "src/generated/parser.tab.cpp"
    break;

  case 25: /* type_specifier: LONG  */
#line 154 "src/parser.y"
               { (yyval.node) = mk("ts", "long"); }
#line 2178 "src/generated/parser.tab.cpp"
    break;

  case 26: /* type_specifier: SIGNED  */
#line 155 "src/parser.y"
               { (yyval.node) = mk("ts", "signed"); }
#line 2184 "src/generated/parser.tab.cpp"
    break;

  case 27: /* type_specifier: UNSIGNED  */
#line 156 "src/parser.y"
               { (yyval.node) = mk("ts", "unsigned"); }
#line 2190 "src/generated/parser.tab.cpp"
    break;

  case 28: /* type_specifier: FILE_KW  */
#line 157 "src/parser.y"
               { (yyval.node) = mk("ts", "FILE"); }
#line 2196 "src/generated/parser.tab.cpp"
    break;

  case 29: /* type_specifier: VA_LIST  */
#line 158 "src/parser.y"
               { (yyval.node) = mk("ts", "va_list"); }
#line 2202 "src/generated/parser.tab.cpp"
    break;

  case 30: /* type_specifier: TYPE_NAME  */
#line 159 "src/parser.y"
                { (yyval.node) = mk("ts", "name:" + (yyvsp[0].token_ptr)->lexeme); }
#line 2208 "src/generated/parser.tab.cpp"
    break;

  case 31: /* type_specifier: struct_or_class_specifier  */
#line 160 "src/parser.y"
                                { (yyval.node) = mk("ts", (yyvsp[0].node)->val, {(yyvsp[0].node)}); }
#line 2214 "src/generated/parser.tab.cpp"
    break;

  case 32: /* $@1: %empty  */
#line 165 "src/parser.y"
                            { g_symTable.addSymbol((yyvsp[-1].token_ptr)->lexeme, SymRole::STRUCT_TAG, "STRUCT"); g_symTable.enterScope(); }
#line 2220 "src/generated/parser.tab.cpp"
    break;

  case 33: /* struct_or_class_specifier: STRUCT IDENTIFIER '{' $@1 struct_decl_list '}'  */
#line 166 "src/parser.y"
                             { g_symTable.exitScope(); (yyval.node) = mk("sdef", "struct:" + (yyvsp[-4].token_ptr)->lexeme, {(yyvsp[-1].node)}); }
#line 2226 "src/generated/parser.tab.cpp"
    break;

  case 34: /* $@2: %empty  */
#line 167 "src/parser.y"
                 { g_symTable.enterScope(); }
#line 2232 "src/generated/parser.tab.cpp"
    break;

  case 35: /* struct_or_class_specifier: STRUCT '{' $@2 struct_decl_list '}'  */
#line 168 "src/parser.y"
        { g_symTable.exitScope(); static int anon = 0; (yyval.node) = mk("sdef", "struct:__anon" + std::to_string(++anon), {(yyvsp[-1].node)}); }
#line 2238 "src/generated/parser.tab.cpp"
    break;

  case 36: /* $@3: %empty  */
#line 169 "src/parser.y"
                           { g_symTable.addSymbol((yyvsp[-1].token_ptr)->lexeme, SymRole::UNION_TAG, "UNION"); g_symTable.enterScope(); }
#line 2244 "src/generated/parser.tab.cpp"
    break;

  case 37: /* struct_or_class_specifier: UNION IDENTIFIER '{' $@3 struct_decl_list '}'  */
#line 170 "src/parser.y"
                             { g_symTable.exitScope(); (yyval.node) = mk("sdef", "union:" + (yyvsp[-4].token_ptr)->lexeme, {(yyvsp[-1].node)}); }
#line 2250 "src/generated/parser.tab.cpp"
    break;

  case 38: /* $@4: %empty  */
#line 171 "src/parser.y"
                { g_symTable.enterScope(); }
#line 2256 "src/generated/parser.tab.cpp"
    break;

  case 39: /* struct_or_class_specifier: UNION '{' $@4 struct_decl_list '}'  */
#line 172 "src/parser.y"
        { g_symTable.exitScope(); static int anon = 0; (yyval.node) = mk("sdef", "union:__anonu" + std::to_string(++anon), {(yyvsp[-1].node)}); }
#line 2262 "src/generated/parser.tab.cpp"
    break;

  case 40: /* $@5: %empty  */
#line 173 "src/parser.y"
                       { g_symTable.addSymbol((yyvsp[0].token_ptr)->lexeme, SymRole::CLASS_TAG, "CLASS"); g_symTable.enterScope(); }
#line 2268 "src/generated/parser.tab.cpp"
    break;

  case 41: /* struct_or_class_specifier: CLASS IDENTIFIER $@5 inheritance_opt '{' struct_decl_list '}'  */
#line 174 "src/parser.y"
                                                 { g_symTable.exitScope(); (yyval.node) = mk("sdef", "class:" + (yyvsp[-5].token_ptr)->lexeme, {(yyvsp[-1].node), (yyvsp[-3].node)}); }
#line 2274 "src/generated/parser.tab.cpp"
    break;

  case 42: /* struct_or_class_specifier: ENUM IDENTIFIER '{' enumerator_list '}'  */
#line 175 "src/parser.y"
                                                  { g_symTable.addSymbol((yyvsp[-3].token_ptr)->lexeme, SymRole::ENUM_TAG, "ENUM"); (yyval.node) = mk("edef", "enum:" + (yyvsp[-3].token_ptr)->lexeme, {(yyvsp[-1].node)}); }
#line 2280 "src/generated/parser.tab.cpp"
    break;

  case 43: /* struct_or_class_specifier: ENUM IDENTIFIER '{' enumerator_list ',' '}'  */
#line 176 "src/parser.y"
                                                  { g_symTable.addSymbol((yyvsp[-4].token_ptr)->lexeme, SymRole::ENUM_TAG, "ENUM"); (yyval.node) = mk("edef", "enum:" + (yyvsp[-4].token_ptr)->lexeme, {(yyvsp[-2].node)}); }
#line 2286 "src/generated/parser.tab.cpp"
    break;

  case 44: /* struct_or_class_specifier: ENUM '{' enumerator_list '}'  */
#line 177 "src/parser.y"
                                                  { (yyval.node) = mk("edef", "enum:", {(yyvsp[-1].node)}); }
#line 2292 "src/generated/parser.tab.cpp"
    break;

  case 45: /* struct_or_class_specifier: STRUCT IDENTIFIER  */
#line 178 "src/parser.y"
                        { (yyval.node) = mk("sref", "struct:" + (yyvsp[0].token_ptr)->lexeme); }
#line 2298 "src/generated/parser.tab.cpp"
    break;

  case 46: /* struct_or_class_specifier: STRUCT TYPE_NAME  */
#line 179 "src/parser.y"
                        { (yyval.node) = mk("sref", "struct:" + (yyvsp[0].token_ptr)->lexeme); }
#line 2304 "src/generated/parser.tab.cpp"
    break;

  case 47: /* struct_or_class_specifier: UNION TYPE_NAME  */
#line 180 "src/parser.y"
                        { (yyval.node) = mk("sref", "union:" + (yyvsp[0].token_ptr)->lexeme); }
#line 2310 "src/generated/parser.tab.cpp"
    break;

  case 48: /* struct_or_class_specifier: CLASS TYPE_NAME  */
#line 181 "src/parser.y"
                        { (yyval.node) = mk("sref", "class:" + (yyvsp[0].token_ptr)->lexeme); }
#line 2316 "src/generated/parser.tab.cpp"
    break;

  case 49: /* struct_or_class_specifier: ENUM TYPE_NAME  */
#line 182 "src/parser.y"
                        { (yyval.node) = mk("sref", "enum:" + (yyvsp[0].token_ptr)->lexeme); }
#line 2322 "src/generated/parser.tab.cpp"
    break;

  case 50: /* enumerator_list: enumerator  */
#line 186 "src/parser.y"
                                     { (yyval.node) = mk("enums", "", {(yyvsp[0].node)}); }
#line 2328 "src/generated/parser.tab.cpp"
    break;

  case 51: /* enumerator_list: enumerator_list ',' enumerator  */
#line 187 "src/parser.y"
                                     { (yyval.node) = (yyvsp[-2].node)->add((yyvsp[0].node)); }
#line 2334 "src/generated/parser.tab.cpp"
    break;

  case 52: /* enumerator: IDENTIFIER  */
#line 191 "src/parser.y"
                                   { (yyval.node) = mk("enumc", (yyvsp[0].token_ptr)->lexeme); }
#line 2340 "src/generated/parser.tab.cpp"
    break;

  case 53: /* enumerator: IDENTIFIER '=' constant_expr  */
#line 192 "src/parser.y"
                                   { (yyval.node) = mk("enumc", (yyvsp[-2].token_ptr)->lexeme, {(yyvsp[0].node)}); }
#line 2346 "src/generated/parser.tab.cpp"
    break;

  case 54: /* $@6: %empty  */
#line 197 "src/parser.y"
                                              { g_symTable.enterScope(); }
#line 2352 "src/generated/parser.tab.cpp"
    break;

  case 55: /* builtin_prototype: declaration_specifiers builtin_name '(' $@6 parameter_list_opt ')' ';'  */
#line 197 "src/parser.y"
                                                                                                      { g_symTable.exitScope(); }
#line 2358 "src/generated/parser.tab.cpp"
    break;

  case 56: /* $@7: %empty  */
#line 198 "src/parser.y"
                                                  { g_symTable.enterScope(); }
#line 2364 "src/generated/parser.tab.cpp"
    break;

  case 57: /* builtin_prototype: declaration_specifiers '*' builtin_name '(' $@7 parameter_list_opt ')' ';'  */
#line 198 "src/parser.y"
                                                                                                          { g_symTable.exitScope(); }
#line 2370 "src/generated/parser.tab.cpp"
    break;

  case 64: /* inheritance_opt: %empty  */
#line 206 "src/parser.y"
                                 { (yyval.node) = nullptr; }
#line 2376 "src/generated/parser.tab.cpp"
    break;

  case 65: /* inheritance_opt: ':' PUBLIC IDENTIFIER  */
#line 207 "src/parser.y"
                                 { (yyval.node) = mk("inherit", (yyvsp[0].token_ptr)->lexeme); }
#line 2382 "src/generated/parser.tab.cpp"
    break;

  case 66: /* inheritance_opt: ':' PRIVATE IDENTIFIER  */
#line 208 "src/parser.y"
                                 { (yyval.node) = mk("inherit", (yyvsp[0].token_ptr)->lexeme); }
#line 2388 "src/generated/parser.tab.cpp"
    break;

  case 67: /* inheritance_opt: ':' PROTECTED IDENTIFIER  */
#line 209 "src/parser.y"
                                 { (yyval.node) = mk("inherit", (yyvsp[0].token_ptr)->lexeme); }
#line 2394 "src/generated/parser.tab.cpp"
    break;

  case 68: /* inheritance_opt: ':' PUBLIC TYPE_NAME  */
#line 210 "src/parser.y"
                                 { (yyval.node) = mk("inherit", (yyvsp[0].token_ptr)->lexeme); }
#line 2400 "src/generated/parser.tab.cpp"
    break;

  case 69: /* inheritance_opt: ':' PRIVATE TYPE_NAME  */
#line 211 "src/parser.y"
                                 { (yyval.node) = mk("inherit", (yyvsp[0].token_ptr)->lexeme); }
#line 2406 "src/generated/parser.tab.cpp"
    break;

  case 70: /* inheritance_opt: ':' PROTECTED TYPE_NAME  */
#line 212 "src/parser.y"
                                 { (yyval.node) = mk("inherit", (yyvsp[0].token_ptr)->lexeme); }
#line 2412 "src/generated/parser.tab.cpp"
    break;

  case 71: /* struct_decl_list: %empty  */
#line 216 "src/parser.y"
                                           { (yyval.node) = mk("members"); }
#line 2418 "src/generated/parser.tab.cpp"
    break;

  case 72: /* struct_decl_list: struct_decl_list declaration  */
#line 217 "src/parser.y"
                                           { (yyval.node) = (yyvsp[-1].node)->add((yyvsp[0].node)); }
#line 2424 "src/generated/parser.tab.cpp"
    break;

  case 73: /* struct_decl_list: struct_decl_list PUBLIC ':'  */
#line 218 "src/parser.y"
                                           { (yyval.node) = (yyvsp[-2].node)->add(mk("access", "public")); }
#line 2430 "src/generated/parser.tab.cpp"
    break;

  case 74: /* struct_decl_list: struct_decl_list PRIVATE ':'  */
#line 219 "src/parser.y"
                                           { (yyval.node) = (yyvsp[-2].node)->add(mk("access", "private")); }
#line 2436 "src/generated/parser.tab.cpp"
    break;

  case 75: /* struct_decl_list: struct_decl_list PROTECTED ':'  */
#line 220 "src/parser.y"
                                           { (yyval.node) = (yyvsp[-2].node)->add(mk("access", "protected")); }
#line 2442 "src/generated/parser.tab.cpp"
    break;

  case 76: /* struct_decl_list: struct_decl_list function_definition  */
#line 221 "src/parser.y"
                                           { (yyval.node) = (yyvsp[-1].node)->add((yyvsp[0].node)); }
#line 2448 "src/generated/parser.tab.cpp"
    break;

  case 77: /* struct_decl_list: struct_decl_list ';'  */
#line 222 "src/parser.y"
                                           { (yyval.node) = (yyvsp[-1].node); }
#line 2454 "src/generated/parser.tab.cpp"
    break;

  case 78: /* struct_decl_list: struct_decl_list FRIEND declaration  */
#line 223 "src/parser.y"
                                           { (yyval.node) = (yyvsp[-2].node)->add(mk("friend", "", {(yyvsp[0].node)})); }
#line 2460 "src/generated/parser.tab.cpp"
    break;

  case 79: /* struct_decl_list: struct_decl_list FRIEND CLASS TYPE_NAME ';'  */
#line 224 "src/parser.y"
                                                   { (yyval.node) = (yyvsp[-4].node)->add(mk("friendclass", (yyvsp[-1].token_ptr)->lexeme)); }
#line 2466 "src/generated/parser.tab.cpp"
    break;

  case 80: /* struct_decl_list: struct_decl_list FRIEND CLASS IDENTIFIER ';'  */
#line 225 "src/parser.y"
                                                   { (yyval.node) = (yyvsp[-4].node)->add(mk("friendclass", (yyvsp[-1].token_ptr)->lexeme)); }
#line 2472 "src/generated/parser.tab.cpp"
    break;

  case 81: /* $@8: %empty  */
#line 226 "src/parser.y"
                                     { g_symTable.enterScope(); }
#line 2478 "src/generated/parser.tab.cpp"
    break;

  case 82: /* struct_decl_list: struct_decl_list TYPE_NAME '(' $@8 parameter_list_opt ')' ctor_init_opt compound_stmt  */
#line 227 "src/parser.y"
        { g_symTable.exitScope(); (yyval.node) = (yyvsp[-7].node)->add(mk("ctor", (yyvsp[-6].token_ptr)->lexeme, {(yyvsp[-3].node), (yyvsp[0].node), (yyvsp[-1].node)})); }
#line 2484 "src/generated/parser.tab.cpp"
    break;

  case 83: /* struct_decl_list: struct_decl_list '~' TYPE_NAME '(' ')' compound_stmt  */
#line 229 "src/parser.y"
        { (yyval.node) = (yyvsp[-5].node)->add(mk("dtor", (yyvsp[-3].token_ptr)->lexeme, {(yyvsp[0].node)})); }
#line 2490 "src/generated/parser.tab.cpp"
    break;

  case 84: /* ctor_init_opt: %empty  */
#line 234 "src/parser.y"
                             { (yyval.node) = nullptr; }
#line 2496 "src/generated/parser.tab.cpp"
    break;

  case 85: /* ctor_init_opt: ':' member_init_list  */
#line 235 "src/parser.y"
                             { (yyval.node) = (yyvsp[0].node); }
#line 2502 "src/generated/parser.tab.cpp"
    break;

  case 86: /* member_init_list: member_init  */
#line 239 "src/parser.y"
                                       { (yyval.node) = mk("meminits", "", {(yyvsp[0].node)}); }
#line 2508 "src/generated/parser.tab.cpp"
    break;

  case 87: /* member_init_list: member_init_list ',' member_init  */
#line 240 "src/parser.y"
                                       { (yyval.node) = (yyvsp[-2].node)->add((yyvsp[0].node)); }
#line 2514 "src/generated/parser.tab.cpp"
    break;

  case 88: /* member_init: IDENTIFIER '(' argument_list_opt ')'  */
#line 244 "src/parser.y"
                                           { (yyval.node) = mk("meminit", (yyvsp[-3].token_ptr)->lexeme, {(yyvsp[-1].node)}); }
#line 2520 "src/generated/parser.tab.cpp"
    break;

  case 89: /* init_declarator_list_opt: %empty  */
#line 248 "src/parser.y"
                           { (yyval.node) = nullptr; }
#line 2526 "src/generated/parser.tab.cpp"
    break;

  case 90: /* init_declarator_list_opt: init_declarator_list  */
#line 249 "src/parser.y"
                           { (yyval.node) = (yyvsp[0].node); }
#line 2532 "src/generated/parser.tab.cpp"
    break;

  case 91: /* init_declarator_list: init_declarator  */
#line 253 "src/parser.y"
                                               { (yyval.node) = mk("inits", "", {(yyvsp[0].node)}); }
#line 2538 "src/generated/parser.tab.cpp"
    break;

  case 92: /* init_declarator_list: init_declarator_list ',' init_declarator  */
#line 254 "src/parser.y"
                                               { (yyval.node) = (yyvsp[-2].node)->add((yyvsp[0].node)); }
#line 2544 "src/generated/parser.tab.cpp"
    break;

  case 93: /* init_declarator: declarator  */
#line 258 "src/parser.y"
                                 { g_symTable.addSymbol((yyvsp[0].node)->val, SymRole::VARIABLE, "VARIABLE"); (yyval.node) = mk("init", "", {(yyvsp[0].node)}); }
#line 2550 "src/generated/parser.tab.cpp"
    break;

  case 94: /* init_declarator: declarator '=' initializer  */
#line 259 "src/parser.y"
                                 { g_symTable.addSymbol((yyvsp[-2].node)->val, SymRole::VARIABLE, "VARIABLE"); (yyval.node) = mk("init", "", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 2556 "src/generated/parser.tab.cpp"
    break;

  case 95: /* pointer_opt: %empty  */
#line 264 "src/parser.y"
                       { (yyval.node) = mk("ptr", ""); }
#line 2562 "src/generated/parser.tab.cpp"
    break;

  case 96: /* pointer_opt: '*'  */
#line 265 "src/parser.y"
                       { (yyval.node) = mk("ptr", "*"); }
#line 2568 "src/generated/parser.tab.cpp"
    break;

  case 97: /* pointer_opt: '&'  */
#line 266 "src/parser.y"
                       { (yyval.node) = mk("ptr", "&"); }
#line 2574 "src/generated/parser.tab.cpp"
    break;

  case 98: /* pointer_opt: pointer_opt '*'  */
#line 267 "src/parser.y"
                       { (yyvsp[-1].node)->val += "*"; (yyval.node) = (yyvsp[-1].node); }
#line 2580 "src/generated/parser.tab.cpp"
    break;

  case 99: /* pointer_opt: pointer_opt '&'  */
#line 268 "src/parser.y"
                       { (yyvsp[-1].node)->val += "&"; (yyval.node) = (yyvsp[-1].node); }
#line 2586 "src/generated/parser.tab.cpp"
    break;

  case 100: /* pointer_opt: pointer_opt CONST  */
#line 269 "src/parser.y"
                        { (yyval.node) = (yyvsp[-1].node); }
#line 2592 "src/generated/parser.tab.cpp"
    break;

  case 101: /* declarator: pointer_opt direct_declarator  */
#line 274 "src/parser.y"
                                    {
          (yyval.node) = (yyvsp[0].node);
          (yyval.node)->kids[0]->val = (yyvsp[-1].node)->val + (yyval.node)->kids[0]->val;
      }
#line 2601 "src/generated/parser.tab.cpp"
    break;

  case 102: /* direct_declarator: IDENTIFIER  */
#line 281 "src/parser.y"
                                        { (yyval.node) = mk("dcl", (yyvsp[0].token_ptr)->lexeme, {mk("ptr", "")}); }
#line 2607 "src/generated/parser.tab.cpp"
    break;

  case 103: /* direct_declarator: IDENTIFIER SCOPE_RES IDENTIFIER  */
#line 282 "src/parser.y"
                                        { (yyval.node) = mk("dcl", (yyvsp[-2].token_ptr)->lexeme + "::" + (yyvsp[0].token_ptr)->lexeme, {mk("ptr", "")}); }
#line 2613 "src/generated/parser.tab.cpp"
    break;

  case 104: /* direct_declarator: CLASS_SCOPE SCOPE_RES IDENTIFIER  */
#line 283 "src/parser.y"
                                        { (yyval.node) = mk("dcl", (yyvsp[-2].token_ptr)->lexeme + "::" + (yyvsp[0].token_ptr)->lexeme, {mk("ptr", "")}); }
#line 2619 "src/generated/parser.tab.cpp"
    break;

  case 105: /* direct_declarator: '(' declarator ')'  */
#line 284 "src/parser.y"
                                        { (yyval.node) = mk("dcl", (yyvsp[-1].node)->val, {mk("ptr", ""), mk("inner", "", {(yyvsp[-1].node)})}); }
#line 2625 "src/generated/parser.tab.cpp"
    break;

  case 106: /* direct_declarator: direct_declarator '[' ']'  */
#line 285 "src/parser.y"
                                        { (yyval.node) = (yyvsp[-2].node)->add(mk("arr")); }
#line 2631 "src/generated/parser.tab.cpp"
    break;

  case 107: /* direct_declarator: direct_declarator '[' expr ']'  */
#line 286 "src/parser.y"
                                        { (yyval.node) = (yyvsp[-3].node)->add(mk("arr", "", {(yyvsp[-1].node)})); }
#line 2637 "src/generated/parser.tab.cpp"
    break;

  case 108: /* direct_declarator: direct_declarator '(' parameter_list_opt ')'  */
#line 287 "src/parser.y"
                                                   { (yyval.node) = (yyvsp[-3].node)->add((yyvsp[-1].node)); }
#line 2643 "src/generated/parser.tab.cpp"
    break;

  case 109: /* direct_declarator: direct_declarator '(' argument_list ')'  */
#line 288 "src/parser.y"
                                                   { (yyval.node) = (yyvsp[-3].node)->add(mk("ctorargs", "", {(yyvsp[-1].node)})); }
#line 2649 "src/generated/parser.tab.cpp"
    break;

  case 110: /* initializer: assignment_expr  */
#line 292 "src/parser.y"
                                   { (yyval.node) = (yyvsp[0].node); }
#line 2655 "src/generated/parser.tab.cpp"
    break;

  case 111: /* initializer: '{' '}'  */
#line 293 "src/parser.y"
                                   { (yyval.node) = mk("ilist"); }
#line 2661 "src/generated/parser.tab.cpp"
    break;

  case 112: /* initializer: '{' initializer_list '}'  */
#line 294 "src/parser.y"
                                   { (yyval.node) = (yyvsp[-1].node); }
#line 2667 "src/generated/parser.tab.cpp"
    break;

  case 113: /* initializer: '{' initializer_list ',' '}'  */
#line 295 "src/parser.y"
                                   { (yyval.node) = (yyvsp[-2].node); }
#line 2673 "src/generated/parser.tab.cpp"
    break;

  case 114: /* initializer_list: initializer_item  */
#line 299 "src/parser.y"
                                            { (yyval.node) = mk("ilist", "", {(yyvsp[0].node)}); }
#line 2679 "src/generated/parser.tab.cpp"
    break;

  case 115: /* initializer_list: initializer_list ',' initializer_item  */
#line 300 "src/parser.y"
                                            { (yyval.node) = (yyvsp[-2].node)->add((yyvsp[0].node)); }
#line 2685 "src/generated/parser.tab.cpp"
    break;

  case 116: /* initializer_item: initializer  */
#line 305 "src/parser.y"
                                    { (yyval.node) = (yyvsp[0].node); }
#line 2691 "src/generated/parser.tab.cpp"
    break;

  case 117: /* initializer_item: designator_list '=' initializer  */
#line 306 "src/parser.y"
                                      { (yyval.node) = (yyvsp[-2].node)->add((yyvsp[0].node)); }
#line 2697 "src/generated/parser.tab.cpp"
    break;

  case 118: /* designator_list: designator  */
#line 310 "src/parser.y"
                                 { (yyval.node) = mk("desig", "", {(yyvsp[0].node)}); }
#line 2703 "src/generated/parser.tab.cpp"
    break;

  case 119: /* designator_list: designator_list designator  */
#line 311 "src/parser.y"
                                 { (yyval.node) = (yyvsp[-1].node)->add((yyvsp[0].node)); }
#line 2709 "src/generated/parser.tab.cpp"
    break;

  case 120: /* designator: '[' constant_expr ']'  */
#line 315 "src/parser.y"
                            { (yyval.node) = mk("didx", "", {(yyvsp[-1].node)}); }
#line 2715 "src/generated/parser.tab.cpp"
    break;

  case 121: /* designator: '.' IDENTIFIER  */
#line 316 "src/parser.y"
                            { (yyval.node) = mk("dfield", (yyvsp[0].token_ptr)->lexeme); }
#line 2721 "src/generated/parser.tab.cpp"
    break;

  case 122: /* function_definition: declaration_specifiers declarator compound_stmt  */
#line 320 "src/parser.y"
                                                      {
          g_symTable.addSymbol((yyvsp[-1].node)->val, SymRole::PROCEDURE, "PROCEDURE");
          (yyval.node) = mk("func", "", {(yyvsp[-2].node), (yyvsp[-1].node), (yyvsp[0].node)});
      }
#line 2730 "src/generated/parser.tab.cpp"
    break;

  case 123: /* function_definition: declaration_specifiers declarator CONST compound_stmt  */
#line 324 "src/parser.y"
                                                            {      /* const method */
          g_symTable.addSymbol((yyvsp[-2].node)->val, SymRole::PROCEDURE, "PROCEDURE");
          (yyval.node) = mk("func", "", {(yyvsp[-3].node), (yyvsp[-2].node), (yyvsp[0].node)});
      }
#line 2739 "src/generated/parser.tab.cpp"
    break;

  case 124: /* parameter_list_opt: %empty  */
#line 331 "src/parser.y"
                     { (yyval.node) = mk("fn"); }
#line 2745 "src/generated/parser.tab.cpp"
    break;

  case 125: /* parameter_list_opt: parameter_list  */
#line 332 "src/parser.y"
                     { (yyval.node) = (yyvsp[0].node); }
#line 2751 "src/generated/parser.tab.cpp"
    break;

  case 126: /* parameter_list: parameter_decl  */
#line 336 "src/parser.y"
                                        { (yyval.node) = mk("fn", "", {(yyvsp[0].node)}); }
#line 2757 "src/generated/parser.tab.cpp"
    break;

  case 127: /* parameter_list: parameter_list ',' parameter_decl  */
#line 337 "src/parser.y"
                                        { (yyval.node) = (yyvsp[-2].node)->add((yyvsp[0].node)); }
#line 2763 "src/generated/parser.tab.cpp"
    break;

  case 128: /* parameter_list: parameter_list ',' ELLIPSIS  */
#line 338 "src/parser.y"
                                        { (yyvsp[-2].node)->val = "..."; (yyval.node) = (yyvsp[-2].node); }
#line 2769 "src/generated/parser.tab.cpp"
    break;

  case 129: /* parameter_decl: declaration_specifiers declarator  */
#line 342 "src/parser.y"
                                        { g_symTable.addSymbol((yyvsp[0].node)->val, SymRole::PARAMETER, "PARAMETER"); (yyval.node) = mk("param", "", {(yyvsp[-1].node), (yyvsp[0].node)}); }
#line 2775 "src/generated/parser.tab.cpp"
    break;

  case 130: /* parameter_decl: declaration_specifiers pointer_opt  */
#line 343 "src/parser.y"
                                         { (yyval.node) = mk("param", "", {(yyvsp[-1].node), mk("dcl", "", {(yyvsp[0].node)})}); }
#line 2781 "src/generated/parser.tab.cpp"
    break;

  case 131: /* $@9: %empty  */
#line 347 "src/parser.y"
          { g_symTable.enterScope(); }
#line 2787 "src/generated/parser.tab.cpp"
    break;

  case 132: /* compound_stmt: '{' $@9 block_item_list_opt '}'  */
#line 347 "src/parser.y"
                                                               { g_symTable.exitScope(); (yyval.node) = (yyvsp[-1].node); }
#line 2793 "src/generated/parser.tab.cpp"
    break;

  case 133: /* block_item_list_opt: %empty  */
#line 351 "src/parser.y"
                      { (yyval.node) = mk("block"); }
#line 2799 "src/generated/parser.tab.cpp"
    break;

  case 134: /* block_item_list_opt: block_item_list  */
#line 352 "src/parser.y"
                      { (yyval.node) = (yyvsp[0].node); }
#line 2805 "src/generated/parser.tab.cpp"
    break;

  case 135: /* block_item_list: statement  */
#line 356 "src/parser.y"
                                { (yyval.node) = mk("block", "", {(yyvsp[0].node)}); }
#line 2811 "src/generated/parser.tab.cpp"
    break;

  case 136: /* block_item_list: block_item_list statement  */
#line 357 "src/parser.y"
                                { (yyval.node) = (yyvsp[-1].node)->add((yyvsp[0].node)); }
#line 2817 "src/generated/parser.tab.cpp"
    break;

  case 137: /* statement: compound_stmt  */
#line 361 "src/parser.y"
                     { (yyval.node) = (yyvsp[0].node); }
#line 2823 "src/generated/parser.tab.cpp"
    break;

  case 138: /* statement: labeled_stmt  */
#line 362 "src/parser.y"
                     { (yyval.node) = (yyvsp[0].node); }
#line 2829 "src/generated/parser.tab.cpp"
    break;

  case 139: /* statement: expr_stmt  */
#line 363 "src/parser.y"
                     { (yyval.node) = (yyvsp[0].node); }
#line 2835 "src/generated/parser.tab.cpp"
    break;

  case 140: /* statement: selection_stmt  */
#line 364 "src/parser.y"
                     { (yyval.node) = (yyvsp[0].node); }
#line 2841 "src/generated/parser.tab.cpp"
    break;

  case 141: /* statement: iteration_stmt  */
#line 365 "src/parser.y"
                     { (yyval.node) = (yyvsp[0].node); }
#line 2847 "src/generated/parser.tab.cpp"
    break;

  case 142: /* statement: jump_stmt  */
#line 366 "src/parser.y"
                     { (yyval.node) = (yyvsp[0].node); }
#line 2853 "src/generated/parser.tab.cpp"
    break;

  case 143: /* statement: declaration  */
#line 367 "src/parser.y"
                     { (yyval.node) = (yyvsp[0].node); }
#line 2859 "src/generated/parser.tab.cpp"
    break;

  case 144: /* labeled_stmt: IDENTIFIER ':' statement  */
#line 371 "src/parser.y"
                               { (yyval.node) = mk("label", (yyvsp[-2].token_ptr)->lexeme, {(yyvsp[0].node)}); }
#line 2865 "src/generated/parser.tab.cpp"
    break;

  case 145: /* expr_stmt: ';'  */
#line 375 "src/parser.y"
               { (yyval.node) = mk("empty"); }
#line 2871 "src/generated/parser.tab.cpp"
    break;

  case 146: /* expr_stmt: expr ';'  */
#line 376 "src/parser.y"
               { (yyval.node) = mk("exprstmt", "", {(yyvsp[-1].node)}); }
#line 2877 "src/generated/parser.tab.cpp"
    break;

  case 147: /* selection_stmt: IF '(' expr ')' statement  */
#line 380 "src/parser.y"
                                                { (yyval.node) = mk("if", "", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 2883 "src/generated/parser.tab.cpp"
    break;

  case 148: /* selection_stmt: IF '(' expr ')' statement ELSE statement  */
#line 381 "src/parser.y"
                                                { (yyval.node) = mk("ifelse", "", {(yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)}); }
#line 2889 "src/generated/parser.tab.cpp"
    break;

  case 149: /* selection_stmt: SWITCH '(' expr ')' compound_stmt  */
#line 382 "src/parser.y"
                                                { (yyval.node) = mk("switch", "", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 2895 "src/generated/parser.tab.cpp"
    break;

  case 150: /* selection_stmt: CASE constant_expr ':' statement  */
#line 383 "src/parser.y"
                                                { (yyval.node) = mk("case", "", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 2901 "src/generated/parser.tab.cpp"
    break;

  case 151: /* selection_stmt: DEFAULT ':' statement  */
#line 384 "src/parser.y"
                                                { (yyval.node) = mk("default", "", {(yyvsp[0].node)}); }
#line 2907 "src/generated/parser.tab.cpp"
    break;

  case 152: /* iteration_stmt: WHILE '(' expr ')' statement  */
#line 388 "src/parser.y"
                                                { (yyval.node) = mk("while", "", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 2913 "src/generated/parser.tab.cpp"
    break;

  case 153: /* iteration_stmt: DO statement WHILE '(' expr ')' ';'  */
#line 389 "src/parser.y"
                                                { (yyval.node) = mk("dowhile", "", {(yyvsp[-5].node), (yyvsp[-2].node)}); }
#line 2919 "src/generated/parser.tab.cpp"
    break;

  case 154: /* iteration_stmt: UNTIL '(' expr ')' statement  */
#line 390 "src/parser.y"
                                                { (yyval.node) = mk("until", "", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 2925 "src/generated/parser.tab.cpp"
    break;

  case 155: /* iteration_stmt: FOR '(' expr_stmt expr_stmt expr_opt ')' statement  */
#line 391 "src/parser.y"
                                                           { (yyval.node) = mk("for", "", {(yyvsp[-4].node), (yyvsp[-3].node), (yyvsp[-2].node), (yyvsp[0].node)}); }
#line 2931 "src/generated/parser.tab.cpp"
    break;

  case 156: /* iteration_stmt: FOR '(' declaration expr_stmt expr_opt ')' statement  */
#line 392 "src/parser.y"
                                                           { (yyval.node) = mk("for", "", {(yyvsp[-4].node), (yyvsp[-3].node), (yyvsp[-2].node), (yyvsp[0].node)}); }
#line 2937 "src/generated/parser.tab.cpp"
    break;

  case 157: /* expr_opt: %empty  */
#line 396 "src/parser.y"
                  { (yyval.node) = mk("empty"); }
#line 2943 "src/generated/parser.tab.cpp"
    break;

  case 158: /* expr_opt: expr  */
#line 397 "src/parser.y"
                  { (yyval.node) = (yyvsp[0].node); }
#line 2949 "src/generated/parser.tab.cpp"
    break;

  case 159: /* jump_stmt: BREAK ';'  */
#line 401 "src/parser.y"
                          { (yyval.node) = mk("break"); }
#line 2955 "src/generated/parser.tab.cpp"
    break;

  case 160: /* jump_stmt: CONTINUE ';'  */
#line 402 "src/parser.y"
                          { (yyval.node) = mk("continue"); }
#line 2961 "src/generated/parser.tab.cpp"
    break;

  case 161: /* jump_stmt: RETURN ';'  */
#line 403 "src/parser.y"
                          { (yyval.node) = mk("return"); }
#line 2967 "src/generated/parser.tab.cpp"
    break;

  case 162: /* jump_stmt: RETURN expr ';'  */
#line 404 "src/parser.y"
                          { (yyval.node) = mk("return", "", {(yyvsp[-1].node)}); }
#line 2973 "src/generated/parser.tab.cpp"
    break;

  case 163: /* jump_stmt: GOTO IDENTIFIER ';'  */
#line 405 "src/parser.y"
                          { (yyval.node) = mk("goto", (yyvsp[-1].token_ptr)->lexeme); }
#line 2979 "src/generated/parser.tab.cpp"
    break;

  case 164: /* expr: assignment_expr  */
#line 409 "src/parser.y"
                               { (yyval.node) = (yyvsp[0].node); }
#line 2985 "src/generated/parser.tab.cpp"
    break;

  case 165: /* expr: expr ',' assignment_expr  */
#line 410 "src/parser.y"
                               { (yyval.node) = mk("comma", "", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 2991 "src/generated/parser.tab.cpp"
    break;

  case 166: /* assignment_expr: binary_expr  */
#line 414 "src/parser.y"
                                               { (yyval.node) = (yyvsp[0].node); }
#line 2997 "src/generated/parser.tab.cpp"
    break;

  case 167: /* assignment_expr: unary_expr assign_op assignment_expr  */
#line 415 "src/parser.y"
                                               { (yyval.node) = mk("assign", (yyvsp[-1].token_ptr)->lexeme, {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3003 "src/generated/parser.tab.cpp"
    break;

  case 168: /* assign_op: '='  */
#line 419 "src/parser.y"
          { (yyval.token_ptr) = new ParsedToken("=", "=", yylineno); }
#line 3009 "src/generated/parser.tab.cpp"
    break;

  case 179: /* constant_expr: binary_expr  */
#line 425 "src/parser.y"
                  { (yyval.node) = (yyvsp[0].node); }
#line 3015 "src/generated/parser.tab.cpp"
    break;

  case 180: /* binary_expr: binary_expr OR_OP binary_expr  */
#line 429 "src/parser.y"
                                     { (yyval.node) = mk("or", "||", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3021 "src/generated/parser.tab.cpp"
    break;

  case 181: /* binary_expr: binary_expr AND_OP binary_expr  */
#line 430 "src/parser.y"
                                     { (yyval.node) = mk("and", "&&", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3027 "src/generated/parser.tab.cpp"
    break;

  case 182: /* binary_expr: binary_expr '|' binary_expr  */
#line 431 "src/parser.y"
                                     { (yyval.node) = mk("bin", "|", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3033 "src/generated/parser.tab.cpp"
    break;

  case 183: /* binary_expr: binary_expr '^' binary_expr  */
#line 432 "src/parser.y"
                                     { (yyval.node) = mk("bin", "^", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3039 "src/generated/parser.tab.cpp"
    break;

  case 184: /* binary_expr: binary_expr '&' binary_expr  */
#line 433 "src/parser.y"
                                     { (yyval.node) = mk("bin", "&", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3045 "src/generated/parser.tab.cpp"
    break;

  case 185: /* binary_expr: binary_expr EQ_OP binary_expr  */
#line 434 "src/parser.y"
                                     { (yyval.node) = mk("rel", "==", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3051 "src/generated/parser.tab.cpp"
    break;

  case 186: /* binary_expr: binary_expr NE_OP binary_expr  */
#line 435 "src/parser.y"
                                     { (yyval.node) = mk("rel", "!=", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3057 "src/generated/parser.tab.cpp"
    break;

  case 187: /* binary_expr: binary_expr '<' binary_expr  */
#line 436 "src/parser.y"
                                     { (yyval.node) = mk("rel", "<", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3063 "src/generated/parser.tab.cpp"
    break;

  case 188: /* binary_expr: binary_expr '>' binary_expr  */
#line 437 "src/parser.y"
                                     { (yyval.node) = mk("rel", ">", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3069 "src/generated/parser.tab.cpp"
    break;

  case 189: /* binary_expr: binary_expr LE_OP binary_expr  */
#line 438 "src/parser.y"
                                     { (yyval.node) = mk("rel", "<=", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3075 "src/generated/parser.tab.cpp"
    break;

  case 190: /* binary_expr: binary_expr GE_OP binary_expr  */
#line 439 "src/parser.y"
                                     { (yyval.node) = mk("rel", ">=", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3081 "src/generated/parser.tab.cpp"
    break;

  case 191: /* binary_expr: binary_expr SHL binary_expr  */
#line 440 "src/parser.y"
                                     { (yyval.node) = mk("bin", "<<", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3087 "src/generated/parser.tab.cpp"
    break;

  case 192: /* binary_expr: binary_expr SHR binary_expr  */
#line 441 "src/parser.y"
                                     { (yyval.node) = mk("bin", ">>", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3093 "src/generated/parser.tab.cpp"
    break;

  case 193: /* binary_expr: binary_expr '+' binary_expr  */
#line 442 "src/parser.y"
                                     { (yyval.node) = mk("bin", "+", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3099 "src/generated/parser.tab.cpp"
    break;

  case 194: /* binary_expr: binary_expr '-' binary_expr  */
#line 443 "src/parser.y"
                                     { (yyval.node) = mk("bin", "-", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3105 "src/generated/parser.tab.cpp"
    break;

  case 195: /* binary_expr: binary_expr '*' binary_expr  */
#line 444 "src/parser.y"
                                     { (yyval.node) = mk("bin", "*", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3111 "src/generated/parser.tab.cpp"
    break;

  case 196: /* binary_expr: binary_expr '/' binary_expr  */
#line 445 "src/parser.y"
                                     { (yyval.node) = mk("bin", "/", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3117 "src/generated/parser.tab.cpp"
    break;

  case 197: /* binary_expr: binary_expr '%' binary_expr  */
#line 446 "src/parser.y"
                                     { (yyval.node) = mk("bin", "%", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3123 "src/generated/parser.tab.cpp"
    break;

  case 198: /* binary_expr: binary_expr '?' expr ':' binary_expr  */
#line 447 "src/parser.y"
                                           { (yyval.node) = mk("ternary", "", {(yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3129 "src/generated/parser.tab.cpp"
    break;

  case 199: /* binary_expr: unary_expr  */
#line 448 "src/parser.y"
                                     { (yyval.node) = (yyvsp[0].node); }
#line 3135 "src/generated/parser.tab.cpp"
    break;

  case 200: /* type_spec_list: type_specifier  */
#line 453 "src/parser.y"
                                    { (yyval.node) = mk("spec", (yyvsp[0].node)->val); for (Node* k : (yyvsp[0].node)->kids) (yyval.node)->add(k); }
#line 3141 "src/generated/parser.tab.cpp"
    break;

  case 201: /* type_spec_list: CONST type_specifier  */
#line 454 "src/parser.y"
                                    { (yyval.node) = mk("spec", (yyvsp[0].node)->val); for (Node* k : (yyvsp[0].node)->kids) (yyval.node)->add(k); }
#line 3147 "src/generated/parser.tab.cpp"
    break;

  case 202: /* type_spec_list: type_spec_list type_specifier  */
#line 455 "src/parser.y"
                                    { (yyval.node) = mergeSpec((yyvsp[-1].node), (yyvsp[0].node)); }
#line 3153 "src/generated/parser.tab.cpp"
    break;

  case 203: /* type_spec_list: type_spec_list CONST  */
#line 456 "src/parser.y"
                                    { (yyval.node) = (yyvsp[-1].node); }
#line 3159 "src/generated/parser.tab.cpp"
    break;

  case 204: /* type_name: type_spec_list pointer_opt  */
#line 460 "src/parser.y"
                                 { (yyval.node) = mk("tname", "", {(yyvsp[-1].node), (yyvsp[0].node)}); }
#line 3165 "src/generated/parser.tab.cpp"
    break;

  case 205: /* unary_expr: postfix_expr  */
#line 464 "src/parser.y"
                          { (yyval.node) = (yyvsp[0].node); }
#line 3171 "src/generated/parser.tab.cpp"
    break;

  case 206: /* unary_expr: INC unary_expr  */
#line 465 "src/parser.y"
                          { (yyval.node) = mk("preinc", "", {(yyvsp[0].node)}); }
#line 3177 "src/generated/parser.tab.cpp"
    break;

  case 207: /* unary_expr: DEC unary_expr  */
#line 466 "src/parser.y"
                          { (yyval.node) = mk("predec", "", {(yyvsp[0].node)}); }
#line 3183 "src/generated/parser.tab.cpp"
    break;

  case 208: /* unary_expr: '&' unary_expr  */
#line 467 "src/parser.y"
                          { (yyval.node) = mk("addr", "", {(yyvsp[0].node)}); }
#line 3189 "src/generated/parser.tab.cpp"
    break;

  case 209: /* unary_expr: '*' unary_expr  */
#line 468 "src/parser.y"
                          { (yyval.node) = mk("deref", "", {(yyvsp[0].node)}); }
#line 3195 "src/generated/parser.tab.cpp"
    break;

  case 210: /* unary_expr: '+' unary_expr  */
#line 469 "src/parser.y"
                          { (yyval.node) = (yyvsp[0].node); }
#line 3201 "src/generated/parser.tab.cpp"
    break;

  case 211: /* unary_expr: '-' unary_expr  */
#line 470 "src/parser.y"
                          { (yyval.node) = mk("neg", "", {(yyvsp[0].node)}); }
#line 3207 "src/generated/parser.tab.cpp"
    break;

  case 212: /* unary_expr: '!' unary_expr  */
#line 471 "src/parser.y"
                          { (yyval.node) = mk("not", "", {(yyvsp[0].node)}); }
#line 3213 "src/generated/parser.tab.cpp"
    break;

  case 213: /* unary_expr: '~' unary_expr  */
#line 472 "src/parser.y"
                          { (yyval.node) = mk("bnot", "", {(yyvsp[0].node)}); }
#line 3219 "src/generated/parser.tab.cpp"
    break;

  case 214: /* unary_expr: '(' type_name ')' unary_expr  */
#line 473 "src/parser.y"
                                              { (yyval.node) = mk("cast", "", {(yyvsp[-2].node), (yyvsp[0].node)}); }
#line 3225 "src/generated/parser.tab.cpp"
    break;

  case 215: /* unary_expr: SIZEOF unary_expr  */
#line 474 "src/parser.y"
                          { (yyval.node) = mk("sizeofe", "", {(yyvsp[0].node)}); }
#line 3231 "src/generated/parser.tab.cpp"
    break;

  case 216: /* unary_expr: SIZEOF '(' type_name ')'  */
#line 475 "src/parser.y"
                                                 { (yyval.node) = mk("sizeoft", "", {(yyvsp[-1].node)}); }
#line 3237 "src/generated/parser.tab.cpp"
    break;

  case 217: /* unary_expr: NEW type_specifier  */
#line 476 "src/parser.y"
                          { (yyval.node) = mk("new", "", {mk("tname", "", {mk("spec", (yyvsp[0].node)->val), mk("ptr", "")})}); }
#line 3243 "src/generated/parser.tab.cpp"
    break;

  case 218: /* unary_expr: NEW type_specifier '(' argument_list_opt ')'  */
#line 477 "src/parser.y"
                                                   { (yyval.node) = mk("new", "", {mk("tname", "", {mk("spec", (yyvsp[-3].node)->val), mk("ptr", "")}), (yyvsp[-1].node)}); }
#line 3249 "src/generated/parser.tab.cpp"
    break;

  case 219: /* unary_expr: NEW type_specifier '[' expr ']'  */
#line 478 "src/parser.y"
                                      { (yyval.node) = mk("newarr", "", {mk("tname", "", {mk("spec", (yyvsp[-3].node)->val), mk("ptr", "")}), (yyvsp[-1].node)}); }
#line 3255 "src/generated/parser.tab.cpp"
    break;

  case 220: /* unary_expr: DELETE unary_expr  */
#line 479 "src/parser.y"
                          { (yyval.node) = mk("delete", "", {(yyvsp[0].node)}); }
#line 3261 "src/generated/parser.tab.cpp"
    break;

  case 221: /* unary_expr: DELETE '[' ']' unary_expr  */
#line 480 "src/parser.y"
                                { (yyval.node) = mk("delete", "[]", {(yyvsp[0].node)}); }
#line 3267 "src/generated/parser.tab.cpp"
    break;

  case 222: /* postfix_expr: primary_expr  */
#line 484 "src/parser.y"
                                    { (yyval.node) = (yyvsp[0].node); }
#line 3273 "src/generated/parser.tab.cpp"
    break;

  case 223: /* postfix_expr: postfix_expr '[' expr ']'  */
#line 485 "src/parser.y"
                                    { (yyval.node) = mk("index", "", {(yyvsp[-3].node), (yyvsp[-1].node)}); }
#line 3279 "src/generated/parser.tab.cpp"
    break;

  case 224: /* postfix_expr: postfix_expr '(' argument_list_opt ')'  */
#line 486 "src/parser.y"
                                             { (yyval.node) = mk("call", "", {(yyvsp[-3].node), (yyvsp[-1].node)}); }
#line 3285 "src/generated/parser.tab.cpp"
    break;

  case 225: /* postfix_expr: postfix_expr '.' IDENTIFIER  */
#line 487 "src/parser.y"
                                    { (yyval.node) = mk("dot", (yyvsp[0].token_ptr)->lexeme, {(yyvsp[-2].node)}); }
#line 3291 "src/generated/parser.tab.cpp"
    break;

  case 226: /* postfix_expr: postfix_expr ARROW IDENTIFIER  */
#line 488 "src/parser.y"
                                    { (yyval.node) = mk("arrow", (yyvsp[0].token_ptr)->lexeme, {(yyvsp[-2].node)}); }
#line 3297 "src/generated/parser.tab.cpp"
    break;

  case 227: /* postfix_expr: postfix_expr SCOPE_RES IDENTIFIER  */
#line 489 "src/parser.y"
                                        { (yyval.node) = mk("scope", (yyvsp[0].token_ptr)->lexeme, {(yyvsp[-2].node)}); }
#line 3303 "src/generated/parser.tab.cpp"
    break;

  case 228: /* postfix_expr: postfix_expr INC  */
#line 490 "src/parser.y"
                                    { (yyval.node) = mk("postinc", "", {(yyvsp[-1].node)}); }
#line 3309 "src/generated/parser.tab.cpp"
    break;

  case 229: /* postfix_expr: postfix_expr DEC  */
#line 491 "src/parser.y"
                                    { (yyval.node) = mk("postdec", "", {(yyvsp[-1].node)}); }
#line 3315 "src/generated/parser.tab.cpp"
    break;

  case 230: /* postfix_expr: builtin_call  */
#line 492 "src/parser.y"
                                    { (yyval.node) = (yyvsp[0].node); }
#line 3321 "src/generated/parser.tab.cpp"
    break;

  case 231: /* builtin_call: PRINTF '(' argument_list_opt ')'  */
#line 496 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "printf", {(yyvsp[-1].node)}); }
#line 3327 "src/generated/parser.tab.cpp"
    break;

  case 232: /* builtin_call: SCANF '(' argument_list_opt ')'  */
#line 497 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "scanf", {(yyvsp[-1].node)}); }
#line 3333 "src/generated/parser.tab.cpp"
    break;

  case 233: /* builtin_call: MALLOC '(' argument_list_opt ')'  */
#line 498 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "malloc", {(yyvsp[-1].node)}); }
#line 3339 "src/generated/parser.tab.cpp"
    break;

  case 234: /* builtin_call: FREE '(' argument_list_opt ')'  */
#line 499 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "free", {(yyvsp[-1].node)}); }
#line 3345 "src/generated/parser.tab.cpp"
    break;

  case 235: /* builtin_call: CALLOC '(' argument_list_opt ')'  */
#line 500 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "calloc", {(yyvsp[-1].node)}); }
#line 3351 "src/generated/parser.tab.cpp"
    break;

  case 236: /* builtin_call: REALLOC '(' argument_list_opt ')'  */
#line 501 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "realloc", {(yyvsp[-1].node)}); }
#line 3357 "src/generated/parser.tab.cpp"
    break;

  case 237: /* builtin_call: FOPEN '(' argument_list_opt ')'  */
#line 502 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "fopen", {(yyvsp[-1].node)}); }
#line 3363 "src/generated/parser.tab.cpp"
    break;

  case 238: /* builtin_call: FCLOSE '(' argument_list_opt ')'  */
#line 503 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "fclose", {(yyvsp[-1].node)}); }
#line 3369 "src/generated/parser.tab.cpp"
    break;

  case 239: /* builtin_call: FREAD '(' argument_list_opt ')'  */
#line 504 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "fread", {(yyvsp[-1].node)}); }
#line 3375 "src/generated/parser.tab.cpp"
    break;

  case 240: /* builtin_call: FWRITE '(' argument_list_opt ')'  */
#line 505 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "fwrite", {(yyvsp[-1].node)}); }
#line 3381 "src/generated/parser.tab.cpp"
    break;

  case 241: /* builtin_call: FPRINTF '(' argument_list_opt ')'  */
#line 506 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "fprintf", {(yyvsp[-1].node)}); }
#line 3387 "src/generated/parser.tab.cpp"
    break;

  case 242: /* builtin_call: FSCANF '(' argument_list_opt ')'  */
#line 507 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "fscanf", {(yyvsp[-1].node)}); }
#line 3393 "src/generated/parser.tab.cpp"
    break;

  case 243: /* builtin_call: FGETS '(' argument_list_opt ')'  */
#line 508 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "fgets", {(yyvsp[-1].node)}); }
#line 3399 "src/generated/parser.tab.cpp"
    break;

  case 244: /* builtin_call: FPUTS '(' argument_list_opt ')'  */
#line 509 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "fputs", {(yyvsp[-1].node)}); }
#line 3405 "src/generated/parser.tab.cpp"
    break;

  case 245: /* builtin_call: FEOF '(' argument_list_opt ')'  */
#line 510 "src/parser.y"
                                        { (yyval.node) = mk("builtin", "feof", {(yyvsp[-1].node)}); }
#line 3411 "src/generated/parser.tab.cpp"
    break;

  case 246: /* builtin_call: VA_START '(' argument_list_opt ')'  */
#line 511 "src/parser.y"
                                         { (yyval.node) = mk("vastart", "", {(yyvsp[-1].node)}); }
#line 3417 "src/generated/parser.tab.cpp"
    break;

  case 247: /* builtin_call: VA_END '(' argument_list_opt ')'  */
#line 512 "src/parser.y"
                                         { (yyval.node) = mk("vaend", "", {(yyvsp[-1].node)}); }
#line 3423 "src/generated/parser.tab.cpp"
    break;

  case 248: /* builtin_call: VA_ARG '(' assignment_expr ',' type_name ')'  */
#line 513 "src/parser.y"
                                                   { (yyval.node) = mk("vaarg", "", {(yyvsp[-3].node), (yyvsp[-1].node)}); }
#line 3429 "src/generated/parser.tab.cpp"
    break;

  case 249: /* argument_list_opt: %empty  */
#line 517 "src/parser.y"
                    { (yyval.node) = mk("args"); }
#line 3435 "src/generated/parser.tab.cpp"
    break;

  case 250: /* argument_list_opt: argument_list  */
#line 518 "src/parser.y"
                    { (yyval.node) = (yyvsp[0].node); }
#line 3441 "src/generated/parser.tab.cpp"
    break;

  case 251: /* argument_list: assignment_expr  */
#line 522 "src/parser.y"
                                        { (yyval.node) = mk("args", "", {(yyvsp[0].node)}); }
#line 3447 "src/generated/parser.tab.cpp"
    break;

  case 252: /* argument_list: argument_list ',' assignment_expr  */
#line 523 "src/parser.y"
                                        { (yyval.node) = (yyvsp[-2].node)->add((yyvsp[0].node)); }
#line 3453 "src/generated/parser.tab.cpp"
    break;

  case 253: /* primary_expr: IDENTIFIER  */
#line 527 "src/parser.y"
                     { (yyval.node) = mk("id", (yyvsp[0].token_ptr)->lexeme); }
#line 3459 "src/generated/parser.tab.cpp"
    break;

  case 254: /* primary_expr: INT_LITERAL  */
#line 528 "src/parser.y"
                     { (yyval.node) = mk("num", (yyvsp[0].token_ptr)->lexeme); }
#line 3465 "src/generated/parser.tab.cpp"
    break;

  case 255: /* primary_expr: FLOAT_LITERAL  */
#line 529 "src/parser.y"
                     { (yyval.node) = mk("fnum", (yyvsp[0].token_ptr)->lexeme); }
#line 3471 "src/generated/parser.tab.cpp"
    break;

  case 256: /* primary_expr: CHAR_LITERAL  */
#line 530 "src/parser.y"
                     { (yyval.node) = mk("chr", (yyvsp[0].token_ptr)->lexeme); }
#line 3477 "src/generated/parser.tab.cpp"
    break;

  case 257: /* primary_expr: string_lit  */
#line 531 "src/parser.y"
                     { (yyval.node) = (yyvsp[0].node); }
#line 3483 "src/generated/parser.tab.cpp"
    break;

  case 258: /* primary_expr: BOOL_LITERAL  */
#line 532 "src/parser.y"
                     { (yyval.node) = mk("num", (yyvsp[0].token_ptr)->lexeme == "true" ? "1" : "0"); }
#line 3489 "src/generated/parser.tab.cpp"
    break;

  case 259: /* primary_expr: THIS  */
#line 533 "src/parser.y"
                     { (yyval.node) = mk("id", "this"); }
#line 3495 "src/generated/parser.tab.cpp"
    break;

  case 260: /* primary_expr: CLASS_SCOPE SCOPE_RES IDENTIFIER  */
#line 534 "src/parser.y"
                                       { (yyval.node) = mk("scope", (yyvsp[0].token_ptr)->lexeme, {mk("id", (yyvsp[-2].token_ptr)->lexeme)}); }
#line 3501 "src/generated/parser.tab.cpp"
    break;

  case 261: /* primary_expr: '(' expr ')'  */
#line 535 "src/parser.y"
                     { (yyval.node) = (yyvsp[-1].node); }
#line 3507 "src/generated/parser.tab.cpp"
    break;

  case 262: /* string_lit: STRING_LITERAL  */
#line 540 "src/parser.y"
                                { (yyval.node) = mk("str", (yyvsp[0].token_ptr)->lexeme); }
#line 3513 "src/generated/parser.tab.cpp"
    break;

  case 263: /* string_lit: string_lit STRING_LITERAL  */
#line 541 "src/parser.y"
                                { (yyvsp[-1].node)->val = (yyvsp[-1].node)->val.substr(0, (yyvsp[-1].node)->val.size() - 1) + (yyvsp[0].token_ptr)->lexeme.substr(1); (yyval.node) = (yyvsp[-1].node); }
#line 3519 "src/generated/parser.tab.cpp"
    break;


#line 3523 "src/generated/parser.tab.cpp"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      yyerror (YY_("syntax error"));
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

#line 544 "src/parser.y"


void yyerror(const char* s) {
    std::cerr << "Syntax error on line " << yylineno << ": " << s << " near '" << yytext << "'\n";
    parse_error = true;
}
