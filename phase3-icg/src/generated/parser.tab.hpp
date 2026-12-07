/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison interface for Yacc-like parsers in C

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

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

#ifndef YY_YY_SRC_GENERATED_PARSER_TAB_HPP_INCLUDED
# define YY_YY_SRC_GENERATED_PARSER_TAB_HPP_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yydebug;
#endif
/* "%code requires" blocks.  */
#line 53 "src/parser.y"

#include "ast.hpp"
#include "semantic_types.hpp"

#line 54 "src/generated/parser.tab.hpp"

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    IDENTIFIER = 258,              /* IDENTIFIER  */
    TYPE_NAME = 259,               /* TYPE_NAME  */
    CLASS_SCOPE = 260,             /* CLASS_SCOPE  */
    INT = 261,                     /* INT  */
    CHAR = 262,                    /* CHAR  */
    FLOAT = 263,                   /* FLOAT  */
    DOUBLE = 264,                  /* DOUBLE  */
    VOID = 265,                    /* VOID  */
    SHORT = 266,                   /* SHORT  */
    LONG = 267,                    /* LONG  */
    SIGNED = 268,                  /* SIGNED  */
    UNSIGNED = 269,                /* UNSIGNED  */
    STRUCT = 270,                  /* STRUCT  */
    ENUM = 271,                    /* ENUM  */
    UNION = 272,                   /* UNION  */
    CLASS = 273,                   /* CLASS  */
    PUBLIC = 274,                  /* PUBLIC  */
    PRIVATE = 275,                 /* PRIVATE  */
    PROTECTED = 276,               /* PROTECTED  */
    THIS = 277,                    /* THIS  */
    STATIC = 278,                  /* STATIC  */
    TYPEDEF = 279,                 /* TYPEDEF  */
    AUTO = 280,                    /* AUTO  */
    CONST = 281,                   /* CONST  */
    VOLATILE = 282,                /* VOLATILE  */
    IF = 283,                      /* IF  */
    ELSE = 284,                    /* ELSE  */
    FOR = 285,                     /* FOR  */
    WHILE = 286,                   /* WHILE  */
    DO = 287,                      /* DO  */
    UNTIL = 288,                   /* UNTIL  */
    SWITCH = 289,                  /* SWITCH  */
    CASE = 290,                    /* CASE  */
    DEFAULT = 291,                 /* DEFAULT  */
    BREAK = 292,                   /* BREAK  */
    CONTINUE = 293,                /* CONTINUE  */
    GOTO = 294,                    /* GOTO  */
    RETURN = 295,                  /* RETURN  */
    PRINTF = 296,                  /* PRINTF  */
    SCANF = 297,                   /* SCANF  */
    MALLOC = 298,                  /* MALLOC  */
    FREE = 299,                    /* FREE  */
    CALLOC = 300,                  /* CALLOC  */
    REALLOC = 301,                 /* REALLOC  */
    FILE_KW = 302,                 /* FILE_KW  */
    FOPEN = 303,                   /* FOPEN  */
    FCLOSE = 304,                  /* FCLOSE  */
    FREAD = 305,                   /* FREAD  */
    FWRITE = 306,                  /* FWRITE  */
    FPRINTF = 307,                 /* FPRINTF  */
    FSCANF = 308,                  /* FSCANF  */
    FGETS = 309,                   /* FGETS  */
    FPUTS = 310,                   /* FPUTS  */
    FEOF = 311,                    /* FEOF  */
    VA_LIST = 312,                 /* VA_LIST  */
    VA_START = 313,                /* VA_START  */
    VA_ARG = 314,                  /* VA_ARG  */
    VA_END = 315,                  /* VA_END  */
    BOOL = 316,                    /* BOOL  */
    NEW = 317,                     /* NEW  */
    DELETE = 318,                  /* DELETE  */
    SIZEOF = 319,                  /* SIZEOF  */
    FRIEND = 320,                  /* FRIEND  */
    INT_LITERAL = 321,             /* INT_LITERAL  */
    FLOAT_LITERAL = 322,           /* FLOAT_LITERAL  */
    CHAR_LITERAL = 323,            /* CHAR_LITERAL  */
    STRING_LITERAL = 324,          /* STRING_LITERAL  */
    BOOL_LITERAL = 325,            /* BOOL_LITERAL  */
    ARROW = 326,                   /* ARROW  */
    ELLIPSIS = 327,                /* ELLIPSIS  */
    SCOPE_RES = 328,               /* SCOPE_RES  */
    INC = 329,                     /* INC  */
    DEC = 330,                     /* DEC  */
    SHL = 331,                     /* SHL  */
    SHR = 332,                     /* SHR  */
    LE_OP = 333,                   /* LE_OP  */
    GE_OP = 334,                   /* GE_OP  */
    EQ_OP = 335,                   /* EQ_OP  */
    NE_OP = 336,                   /* NE_OP  */
    AND_OP = 337,                  /* AND_OP  */
    OR_OP = 338,                   /* OR_OP  */
    PLUS_ASSIGN = 339,             /* PLUS_ASSIGN  */
    MINUS_ASSIGN = 340,            /* MINUS_ASSIGN  */
    MUL_ASSIGN = 341,              /* MUL_ASSIGN  */
    DIV_ASSIGN = 342,              /* DIV_ASSIGN  */
    MOD_ASSIGN = 343,              /* MOD_ASSIGN  */
    AND_ASSIGN = 344,              /* AND_ASSIGN  */
    OR_ASSIGN = 345,               /* OR_ASSIGN  */
    XOR_ASSIGN = 346,              /* XOR_ASSIGN  */
    SHL_ASSIGN = 347,              /* SHL_ASSIGN  */
    SHR_ASSIGN = 348,              /* SHR_ASSIGN  */
    UMINUS = 349,                  /* UMINUS  */
    ADDR = 350,                    /* ADDR  */
    DEREF = 351,                   /* DEREF  */
    CAST = 352,                    /* CAST  */
    SIZEOF_TYPE = 353,             /* SIZEOF_TYPE  */
    IFX = 354                      /* IFX  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 58 "src/parser.y"

    ParsedToken* token_ptr;
    Node* node;

#line 175 "src/generated/parser.tab.hpp"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE yylval;


int yyparse (void);


#endif /* !YY_YY_SRC_GENERATED_PARSER_TAB_HPP_INCLUDED  */
