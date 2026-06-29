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
#line 1 "parser.y"

#include <stdio.h>
#include <stdlib.h>

int yylex(void);
void yyerror(const char *message);

extern FILE *yyin;
extern int yylineno;

static FILE *g_output = NULL;

static void print_node(const char *name) {
    if (g_output != NULL) {
        fprintf(g_output, "<%s>\n", name);
    }
}

#line 90 "parser.tab.c"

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

#include "generated_syntax_parser.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_CONST = 3,                      /* CONST  */
  YYSYMBOL_INT = 4,                        /* INT  */
  YYSYMBOL_FLOAT = 5,                      /* FLOAT  */
  YYSYMBOL_VOID = 6,                       /* VOID  */
  YYSYMBOL_IF = 7,                         /* IF  */
  YYSYMBOL_ELSE = 8,                       /* ELSE  */
  YYSYMBOL_WHILE = 9,                      /* WHILE  */
  YYSYMBOL_BREAK = 10,                     /* BREAK  */
  YYSYMBOL_CONTINUE = 11,                  /* CONTINUE  */
  YYSYMBOL_RETURN = 12,                    /* RETURN  */
  YYSYMBOL_IDENT = 13,                     /* IDENT  */
  YYSYMBOL_INT_CONST = 14,                 /* INT_CONST  */
  YYSYMBOL_OR = 15,                        /* OR  */
  YYSYMBOL_AND = 16,                       /* AND  */
  YYSYMBOL_EQ = 17,                        /* EQ  */
  YYSYMBOL_NEQ = 18,                       /* NEQ  */
  YYSYMBOL_LE = 19,                        /* LE  */
  YYSYMBOL_GE = 20,                        /* GE  */
  YYSYMBOL_LOWER_THAN_ELSE = 21,           /* LOWER_THAN_ELSE  */
  YYSYMBOL_22_ = 22,                       /* ';'  */
  YYSYMBOL_23_ = 23,                       /* ')'  */
  YYSYMBOL_24_ = 24,                       /* '('  */
  YYSYMBOL_25_ = 25,                       /* ','  */
  YYSYMBOL_26_ = 26,                       /* '='  */
  YYSYMBOL_27_ = 27,                       /* '['  */
  YYSYMBOL_28_ = 28,                       /* ']'  */
  YYSYMBOL_29_ = 29,                       /* '{'  */
  YYSYMBOL_30_ = 30,                       /* '}'  */
  YYSYMBOL_31_ = 31,                       /* '+'  */
  YYSYMBOL_32_ = 32,                       /* '-'  */
  YYSYMBOL_33_ = 33,                       /* '!'  */
  YYSYMBOL_34_ = 34,                       /* '*'  */
  YYSYMBOL_35_ = 35,                       /* '/'  */
  YYSYMBOL_36_ = 36,                       /* '%'  */
  YYSYMBOL_37_ = 37,                       /* '<'  */
  YYSYMBOL_38_ = 38,                       /* '>'  */
  YYSYMBOL_YYACCEPT = 39,                  /* $accept  */
  YYSYMBOL_CompUnit = 40,                  /* CompUnit  */
  YYSYMBOL_CompUnitItems = 41,             /* CompUnitItems  */
  YYSYMBOL_CompUnitItem = 42,              /* CompUnitItem  */
  YYSYMBOL_ExternalAfterIdent = 43,        /* ExternalAfterIdent  */
  YYSYMBOL_44_1 = 44,                      /* $@1  */
  YYSYMBOL_FuncDefTail = 45,               /* FuncDefTail  */
  YYSYMBOL_FuncLParen = 46,                /* FuncLParen  */
  YYSYMBOL_Decl = 47,                      /* Decl  */
  YYSYMBOL_ConstDecl = 48,                 /* ConstDecl  */
  YYSYMBOL_ConstDefList = 49,              /* ConstDefList  */
  YYSYMBOL_ConstDef = 50,                  /* ConstDef  */
  YYSYMBOL_ConstDefDims = 51,              /* ConstDefDims  */
  YYSYMBOL_ConstInitVal = 52,              /* ConstInitVal  */
  YYSYMBOL_ConstInitValList = 53,          /* ConstInitValList  */
  YYSYMBOL_VarDecl = 54,                   /* VarDecl  */
  YYSYMBOL_VarDefMore = 55,                /* VarDefMore  */
  YYSYMBOL_VarDef = 56,                    /* VarDef  */
  YYSYMBOL_VarDefRest = 57,                /* VarDefRest  */
  YYSYMBOL_VarDefDims = 58,                /* VarDefDims  */
  YYSYMBOL_InitVal = 59,                   /* InitVal  */
  YYSYMBOL_InitValList = 60,               /* InitValList  */
  YYSYMBOL_BType = 61,                     /* BType  */
  YYSYMBOL_FuncFParams = 62,               /* FuncFParams  */
  YYSYMBOL_FuncFParamList = 63,            /* FuncFParamList  */
  YYSYMBOL_FuncFParam = 64,                /* FuncFParam  */
  YYSYMBOL_FuncFParamTail = 65,            /* FuncFParamTail  */
  YYSYMBOL_FuncFParamDims = 66,            /* FuncFParamDims  */
  YYSYMBOL_Block = 67,                     /* Block  */
  YYSYMBOL_BlockItemList = 68,             /* BlockItemList  */
  YYSYMBOL_BlockItem = 69,                 /* BlockItem  */
  YYSYMBOL_Stmt = 70,                      /* Stmt  */
  YYSYMBOL_Exp = 71,                       /* Exp  */
  YYSYMBOL_Cond = 72,                      /* Cond  */
  YYSYMBOL_LVal = 73,                      /* LVal  */
  YYSYMBOL_LValDims = 74,                  /* LValDims  */
  YYSYMBOL_PrimaryExp = 75,                /* PrimaryExp  */
  YYSYMBOL_Number = 76,                    /* Number  */
  YYSYMBOL_UnaryExp = 77,                  /* UnaryExp  */
  YYSYMBOL_UnaryOp = 78,                   /* UnaryOp  */
  YYSYMBOL_FuncRParams = 79,               /* FuncRParams  */
  YYSYMBOL_FuncRParamsList = 80,           /* FuncRParamsList  */
  YYSYMBOL_MulExp = 81,                    /* MulExp  */
  YYSYMBOL_AddExp = 82,                    /* AddExp  */
  YYSYMBOL_RelExp = 83,                    /* RelExp  */
  YYSYMBOL_EqExp = 84,                     /* EqExp  */
  YYSYMBOL_LAndExp = 85,                   /* LAndExp  */
  YYSYMBOL_LOrExp = 86,                    /* LOrExp  */
  YYSYMBOL_ConstExp = 87                   /* ConstExp  */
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
typedef yytype_uint8 yy_state_t;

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

#if 1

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
#endif /* 1 */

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
#define YYFINAL  12
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   235

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  39
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  49
/* YYNRULES -- Number of rules.  */
#define YYNRULES  105
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  182

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   276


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
       2,     2,     2,    33,     2,     2,     2,    36,     2,     2,
      24,    23,    34,    31,    25,    32,     2,    35,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,    22,
      37,    26,    38,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,    27,     2,    28,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,    29,     2,    30,     2,     2,     2,     2,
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
      15,    16,    17,    18,    19,    20,    21
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,    34,    34,    38,    39,    43,    44,    45,    49,    50,
      50,    54,    55,    59,    63,    64,    68,    72,    73,    77,
      81,    82,    86,    87,    88,    92,    93,    97,   101,   102,
     106,   110,   111,   115,   116,   120,   121,   122,   126,   127,
     131,   132,   136,   140,   141,   145,   149,   150,   154,   155,
     159,   160,   164,   165,   169,   170,   174,   175,   176,   177,
     178,   179,   180,   181,   182,   183,   184,   188,   192,   196,
     200,   201,   205,   206,   207,   211,   215,   216,   217,   218,
     222,   223,   224,   228,   232,   233,   237,   238,   239,   240,
     244,   245,   246,   250,   251,   252,   253,   254,   258,   259,
     260,   264,   265,   269,   270,   274
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if 1
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "CONST", "INT",
  "FLOAT", "VOID", "IF", "ELSE", "WHILE", "BREAK", "CONTINUE", "RETURN",
  "IDENT", "INT_CONST", "OR", "AND", "EQ", "NEQ", "LE", "GE",
  "LOWER_THAN_ELSE", "';'", "')'", "'('", "','", "'='", "'['", "']'",
  "'{'", "'}'", "'+'", "'-'", "'!'", "'*'", "'/'", "'%'", "'<'", "'>'",
  "$accept", "CompUnit", "CompUnitItems", "CompUnitItem",
  "ExternalAfterIdent", "$@1", "FuncDefTail", "FuncLParen", "Decl",
  "ConstDecl", "ConstDefList", "ConstDef", "ConstDefDims", "ConstInitVal",
  "ConstInitValList", "VarDecl", "VarDefMore", "VarDef", "VarDefRest",
  "VarDefDims", "InitVal", "InitValList", "BType", "FuncFParams",
  "FuncFParamList", "FuncFParam", "FuncFParamTail", "FuncFParamDims",
  "Block", "BlockItemList", "BlockItem", "Stmt", "Exp", "Cond", "LVal",
  "LValDims", "PrimaryExp", "Number", "UnaryExp", "UnaryOp", "FuncRParams",
  "FuncRParamsList", "MulExp", "AddExp", "RelExp", "EqExp", "LAndExp",
  "LOrExp", "ConstExp", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-145)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      61,    21,  -145,  -145,     4,    45,    61,  -145,  -145,    70,
      80,    34,  -145,  -145,    34,  -145,    -9,  -145,  -145,  -145,
      16,  -145,  -145,  -145,    49,    53,  -145,    80,    66,    87,
      82,    90,  -145,  -145,    89,   202,   175,   202,  -145,   132,
    -145,    92,    66,    21,    31,    83,  -145,   202,    -2,  -145,
    -145,  -145,  -145,  -145,  -145,  -145,  -145,  -145,   202,    62,
      41,    41,   110,    30,  -145,  -145,   121,    93,   126,   129,
     130,   187,  -145,  -145,  -145,  -145,  -145,   140,  -145,   163,
    -145,  -145,   133,   131,   141,  -145,  -145,  -145,  -145,   140,
     199,   144,   135,  -145,  -145,    -6,  -145,   202,   202,   202,
     202,   202,  -145,  -145,  -145,     7,  -145,   202,   202,  -145,
    -145,  -145,   137,  -145,  -145,  -145,  -145,  -145,   202,  -145,
    -145,  -145,  -145,   155,   154,   202,  -145,    89,  -145,  -145,
    -145,  -145,    62,    62,   175,  -145,   157,    41,    32,    94,
     165,   145,   159,  -145,  -145,    46,   161,   164,  -145,   202,
     156,  -145,  -145,    77,   202,   202,   202,   202,   202,   202,
     202,   202,    77,  -145,  -145,   202,  -145,  -145,   178,    41,
      41,    41,    41,    32,    32,    94,   165,  -145,   162,    77,
    -145,  -145
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       0,     0,    40,    41,     0,     0,     2,     3,     5,     0,
       0,     0,     1,     4,    33,    20,     0,    17,    13,     6,
       0,     7,     8,     9,    31,     0,    16,     0,     0,     0,
       0,    42,    43,    28,     0,     0,     0,     0,    18,     0,
      11,    46,     0,     0,     0,    70,    75,     0,     0,    80,
      81,    82,    32,    35,    73,    76,    74,    86,     0,    90,
      67,   105,     0,     0,    19,    22,     0,     0,     0,     0,
       0,     0,    57,    50,    54,    14,    15,     0,    59,     0,
      52,    55,     0,    73,     0,    45,    12,    44,    10,     0,
       0,    69,     0,    36,    38,     0,    79,     0,     0,     0,
       0,     0,    34,    23,    25,     0,    21,     0,     0,    63,
      64,    65,     0,    33,    28,    51,    53,    58,     0,    48,
      29,    77,    84,     0,    83,     0,    72,     0,    37,    87,
      88,    89,    91,    92,     0,    24,     0,    93,    98,   101,
     103,    68,     0,    66,    30,     0,     0,    47,    78,     0,
       0,    39,    26,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    27,    56,     0,    85,    71,    60,    96,
      97,    94,    95,    99,   100,   102,   104,    62,     0,     0,
      49,    61
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -145,  -145,  -145,   191,  -145,  -145,   184,  -145,  -145,   -29,
    -145,   176,  -145,   -60,  -145,  -145,    88,   116,    97,  -145,
     -46,  -145,     3,  -145,  -145,   171,  -145,  -145,    13,  -145,
     138,  -144,   -33,   113,   -39,  -145,  -145,  -145,   -50,  -145,
    -145,  -145,    33,   -30,   -11,    64,    67,  -145,    -1
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_uint8 yydefgoto[] =
{
       0,     5,     6,     7,    21,    33,    19,    20,    74,     8,
      16,    17,    25,    64,   105,    76,    44,   114,    23,    24,
      52,    95,     9,    30,    31,    32,    85,   147,    78,    79,
      80,    81,    82,   136,    54,    91,    55,    56,    57,    58,
     123,   124,    59,    60,   138,   139,   140,   141,    65
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_uint8 yytable[] =
{
      83,    53,    94,   104,    10,    61,    61,    61,    96,   168,
      75,    45,    46,    26,    92,    53,    27,    11,   177,   127,
       2,     3,    47,    29,   128,     2,     3,    48,    93,    49,
      50,    51,   134,    61,    62,   181,    66,   135,   112,    28,
      83,    40,    77,    45,    46,    12,    29,   129,   130,   131,
      75,   154,   155,    88,    47,    86,    89,   122,    18,    63,
     103,    49,    50,    51,     1,     2,     3,     4,   163,   156,
     157,    89,   100,   101,   152,    34,    35,   137,   137,    36,
      37,   151,    77,    14,    67,   146,    68,    69,    70,    71,
      45,    46,   150,    15,    53,    39,    97,    98,    99,    72,
      41,    47,    45,    46,    61,    42,    39,    90,    49,    50,
      51,   158,   159,    47,    83,    43,   166,   107,    48,    84,
      49,    50,    51,    83,   169,   170,   171,   172,   137,   137,
     137,   137,   178,   132,   133,     1,     2,     3,   102,    67,
      83,    68,    69,    70,    71,    45,    46,   173,   174,   106,
     108,   109,   110,   113,    72,   117,    47,   118,   126,   143,
     161,    39,    73,    49,    50,    51,     1,     2,     3,   119,
      67,   125,    68,    69,    70,    71,    45,    46,   148,   149,
     153,   160,   162,   164,   167,    72,   179,    47,    45,    46,
     180,   165,    39,   115,    49,    50,    51,    13,    22,    47,
      45,    46,   145,    38,    63,   120,    49,    50,    51,   111,
     144,    47,    45,    46,    87,    45,    46,   116,    49,    50,
      51,   142,   121,    47,   175,     0,    47,     0,   176,     0,
      49,    50,    51,    49,    50,    51
};

static const yytype_int16 yycheck[] =
{
      39,    34,    48,    63,     1,    35,    36,    37,    58,   153,
      39,    13,    14,    22,    47,    48,    25,    13,   162,    25,
       4,     5,    24,    20,    30,     4,     5,    29,    30,    31,
      32,    33,    25,    63,    35,   179,    37,    30,    71,    23,
      79,    28,    39,    13,    14,     0,    43,    97,    98,    99,
      79,    19,    20,    22,    24,    42,    25,    90,    24,    29,
      30,    31,    32,    33,     3,     4,     5,     6,    22,    37,
      38,    25,    31,    32,   134,    26,    27,   107,   108,    26,
      27,   127,    79,    13,     7,   118,     9,    10,    11,    12,
      13,    14,   125,    13,   127,    29,    34,    35,    36,    22,
      13,    24,    13,    14,   134,    23,    29,    24,    31,    32,
      33,    17,    18,    24,   153,    25,   149,    24,    29,    27,
      31,    32,    33,   162,   154,   155,   156,   157,   158,   159,
     160,   161,   165,   100,   101,     3,     4,     5,    28,     7,
     179,     9,    10,    11,    12,    13,    14,   158,   159,    28,
      24,    22,    22,    13,    22,    22,    24,    26,    23,    22,
      15,    29,    30,    31,    32,    33,     3,     4,     5,    28,
       7,    27,     9,    10,    11,    12,    13,    14,    23,    25,
      23,    16,    23,    22,    28,    22,     8,    24,    13,    14,
      28,    27,    29,    30,    31,    32,    33,     6,    14,    24,
      13,    14,   114,    27,    29,    89,    31,    32,    33,    22,
     113,    24,    13,    14,    43,    13,    14,    79,    31,    32,
      33,   108,    23,    24,   160,    -1,    24,    -1,   161,    -1,
      31,    32,    33,    31,    32,    33
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,     3,     4,     5,     6,    40,    41,    42,    48,    61,
      61,    13,     0,    42,    13,    13,    49,    50,    24,    45,
      46,    43,    45,    57,    58,    51,    22,    25,    23,    61,
      62,    63,    64,    44,    26,    27,    26,    27,    50,    29,
      67,    13,    23,    25,    55,    13,    14,    24,    29,    31,
      32,    33,    59,    71,    73,    75,    76,    77,    78,    81,
      82,    82,    87,    29,    52,    87,    87,     7,     9,    10,
      11,    12,    22,    30,    47,    48,    54,    61,    67,    68,
      69,    70,    71,    73,    27,    65,    67,    64,    22,    25,
      24,    74,    71,    30,    59,    60,    77,    34,    35,    36,
      31,    32,    28,    30,    52,    53,    28,    24,    24,    22,
      22,    22,    71,    13,    56,    30,    69,    22,    26,    28,
      56,    23,    71,    79,    80,    27,    23,    25,    30,    77,
      77,    77,    81,    81,    25,    30,    72,    82,    83,    84,
      85,    86,    72,    22,    57,    55,    71,    66,    23,    25,
      71,    59,    52,    23,    19,    20,    37,    38,    17,    18,
      16,    15,    23,    22,    22,    27,    71,    28,    70,    82,
      82,    82,    82,    83,    83,    84,    85,    70,    71,     8,
      28,    70
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    39,    40,    41,    41,    42,    42,    42,    43,    44,
      43,    45,    45,    46,    47,    47,    48,    49,    49,    50,
      51,    51,    52,    52,    52,    53,    53,    54,    55,    55,
      56,    57,    57,    58,    58,    59,    59,    59,    60,    60,
      61,    61,    62,    63,    63,    64,    65,    65,    66,    66,
      67,    67,    68,    68,    69,    69,    70,    70,    70,    70,
      70,    70,    70,    70,    70,    70,    70,    71,    72,    73,
      74,    74,    75,    75,    75,    76,    77,    77,    77,    77,
      78,    78,    78,    79,    80,    80,    81,    81,    81,    81,
      82,    82,    82,    83,    83,    83,    83,    83,    84,    84,
      84,    85,    85,    86,    86,    87
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     1,     1,     2,     1,     3,     3,     1,     0,
       4,     3,     4,     1,     1,     1,     4,     1,     3,     4,
       0,     4,     1,     2,     3,     1,     3,     4,     0,     3,
       2,     1,     3,     0,     4,     1,     2,     3,     1,     3,
       1,     1,     1,     1,     3,     3,     0,     3,     0,     4,
       2,     3,     1,     2,     1,     1,     4,     1,     2,     1,
       5,     7,     5,     2,     2,     2,     3,     1,     1,     2,
       0,     4,     3,     1,     1,     1,     1,     3,     4,     2,
       1,     1,     1,     1,     1,     3,     1,     3,     3,     3,
       1,     3,     3,     1,     3,     3,     3,     3,     1,     3,
       3,     1,     3,     1,     3,     1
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


/* Context of a parse error.  */
typedef struct
{
  yy_state_t *yyssp;
  yysymbol_kind_t yytoken;
} yypcontext_t;

/* Put in YYARG at most YYARGN of the expected tokens given the
   current YYCTX, and return the number of tokens stored in YYARG.  If
   YYARG is null, return the number of expected tokens (guaranteed to
   be less than YYNTOKENS).  Return YYENOMEM on memory exhaustion.
   Return 0 if there are more than YYARGN expected tokens, yet fill
   YYARG up to YYARGN. */
static int
yypcontext_expected_tokens (const yypcontext_t *yyctx,
                            yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  int yyn = yypact[+*yyctx->yyssp];
  if (!yypact_value_is_default (yyn))
    {
      /* Start YYX at -YYN if negative to avoid negative indexes in
         YYCHECK.  In other words, skip the first -YYN actions for
         this state because they are default actions.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;
      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yyx;
      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
        if (yycheck[yyx + yyn] == yyx && yyx != YYSYMBOL_YYerror
            && !yytable_value_is_error (yytable[yyx + yyn]))
          {
            if (!yyarg)
              ++yycount;
            else if (yycount == yyargn)
              return 0;
            else
              yyarg[yycount++] = YY_CAST (yysymbol_kind_t, yyx);
          }
    }
  if (yyarg && yycount == 0 && 0 < yyargn)
    yyarg[0] = YYSYMBOL_YYEMPTY;
  return yycount;
}




#ifndef yystrlen
# if defined __GLIBC__ && defined _STRING_H
#  define yystrlen(S) (YY_CAST (YYPTRDIFF_T, strlen (S)))
# else
/* Return the length of YYSTR.  */
static YYPTRDIFF_T
yystrlen (const char *yystr)
{
  YYPTRDIFF_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
# endif
#endif

#ifndef yystpcpy
# if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#  define yystpcpy stpcpy
# else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
static char *
yystpcpy (char *yydest, const char *yysrc)
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
# endif
#endif

#ifndef yytnamerr
/* Copy to YYRES the contents of YYSTR after stripping away unnecessary
   quotes and backslashes, so that it's suitable for yyerror.  The
   heuristic is that double-quoting is unnecessary unless the string
   contains an apostrophe, a comma, or backslash (other than
   backslash-backslash).  YYSTR is taken from yytname.  If YYRES is
   null, do not copy; instead, return the length of what the result
   would have been.  */
static YYPTRDIFF_T
yytnamerr (char *yyres, const char *yystr)
{
  if (*yystr == '"')
    {
      YYPTRDIFF_T yyn = 0;
      char const *yyp = yystr;
      for (;;)
        switch (*++yyp)
          {
          case '\'':
          case ',':
            goto do_not_strip_quotes;

          case '\\':
            if (*++yyp != '\\')
              goto do_not_strip_quotes;
            else
              goto append;

          append:
          default:
            if (yyres)
              yyres[yyn] = *yyp;
            yyn++;
            break;

          case '"':
            if (yyres)
              yyres[yyn] = '\0';
            return yyn;
          }
    do_not_strip_quotes: ;
    }

  if (yyres)
    return yystpcpy (yyres, yystr) - yyres;
  else
    return yystrlen (yystr);
}
#endif


static int
yy_syntax_error_arguments (const yypcontext_t *yyctx,
                           yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  /* There are many possibilities here to consider:
     - If this state is a consistent state with a default action, then
       the only way this function was invoked is if the default action
       is an error action.  In that case, don't check for expected
       tokens because there are none.
     - The only way there can be no lookahead present (in yychar) is if
       this state is a consistent state with a default action.  Thus,
       detecting the absence of a lookahead is sufficient to determine
       that there is no unexpected or expected token to report.  In that
       case, just report a simple "syntax error".
     - Don't assume there isn't a lookahead just because this state is a
       consistent state with a default action.  There might have been a
       previous inconsistent state, consistent state with a non-default
       action, or user semantic action that manipulated yychar.
     - Of course, the expected token list depends on states to have
       correct lookahead information, and it depends on the parser not
       to perform extra reductions after fetching a lookahead from the
       scanner and before detecting a syntax error.  Thus, state merging
       (from LALR or IELR) and default reductions corrupt the expected
       token list.  However, the list is correct for canonical LR with
       one exception: it will still contain any token that will not be
       accepted due to an error action in a later state.
  */
  if (yyctx->yytoken != YYSYMBOL_YYEMPTY)
    {
      int yyn;
      if (yyarg)
        yyarg[yycount] = yyctx->yytoken;
      ++yycount;
      yyn = yypcontext_expected_tokens (yyctx,
                                        yyarg ? yyarg + 1 : yyarg, yyargn - 1);
      if (yyn == YYENOMEM)
        return YYENOMEM;
      else
        yycount += yyn;
    }
  return yycount;
}

/* Copy into *YYMSG, which is of size *YYMSG_ALLOC, an error message
   about the unexpected token YYTOKEN for the state stack whose top is
   YYSSP.

   Return 0 if *YYMSG was successfully written.  Return -1 if *YYMSG is
   not large enough to hold the message.  In that case, also set
   *YYMSG_ALLOC to the required number of bytes.  Return YYENOMEM if the
   required number of bytes is too large to store.  */
static int
yysyntax_error (YYPTRDIFF_T *yymsg_alloc, char **yymsg,
                const yypcontext_t *yyctx)
{
  enum { YYARGS_MAX = 5 };
  /* Internationalized format string. */
  const char *yyformat = YY_NULLPTR;
  /* Arguments of yyformat: reported tokens (one for the "unexpected",
     one per "expected"). */
  yysymbol_kind_t yyarg[YYARGS_MAX];
  /* Cumulated lengths of YYARG.  */
  YYPTRDIFF_T yysize = 0;

  /* Actual size of YYARG. */
  int yycount = yy_syntax_error_arguments (yyctx, yyarg, YYARGS_MAX);
  if (yycount == YYENOMEM)
    return YYENOMEM;

  switch (yycount)
    {
#define YYCASE_(N, S)                       \
      case N:                               \
        yyformat = S;                       \
        break
    default: /* Avoid compiler warnings. */
      YYCASE_(0, YY_("syntax error"));
      YYCASE_(1, YY_("syntax error, unexpected %s"));
      YYCASE_(2, YY_("syntax error, unexpected %s, expecting %s"));
      YYCASE_(3, YY_("syntax error, unexpected %s, expecting %s or %s"));
      YYCASE_(4, YY_("syntax error, unexpected %s, expecting %s or %s or %s"));
      YYCASE_(5, YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s"));
#undef YYCASE_
    }

  /* Compute error message size.  Don't count the "%s"s, but reserve
     room for the terminator.  */
  yysize = yystrlen (yyformat) - 2 * yycount + 1;
  {
    int yyi;
    for (yyi = 0; yyi < yycount; ++yyi)
      {
        YYPTRDIFF_T yysize1
          = yysize + yytnamerr (YY_NULLPTR, yytname[yyarg[yyi]]);
        if (yysize <= yysize1 && yysize1 <= YYSTACK_ALLOC_MAXIMUM)
          yysize = yysize1;
        else
          return YYENOMEM;
      }
  }

  if (*yymsg_alloc < yysize)
    {
      *yymsg_alloc = 2 * yysize;
      if (! (yysize <= *yymsg_alloc
             && *yymsg_alloc <= YYSTACK_ALLOC_MAXIMUM))
        *yymsg_alloc = YYSTACK_ALLOC_MAXIMUM;
      return -1;
    }

  /* Avoid sprintf, as that infringes on the user's name space.
     Don't have undefined behavior even if the translation
     produced a string with the wrong number of "%s"s.  */
  {
    char *yyp = *yymsg;
    int yyi = 0;
    while ((*yyp = *yyformat) != '\0')
      if (*yyp == '%' && yyformat[1] == 's' && yyi < yycount)
        {
          yyp += yytnamerr (yyp, yytname[yyarg[yyi++]]);
          yyformat += 2;
        }
      else
        {
          ++yyp;
          ++yyformat;
        }
  }
  return 0;
}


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

  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYPTRDIFF_T yymsg_alloc = sizeof yymsgbuf;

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
  case 2: /* CompUnit: CompUnitItems  */
#line 34 "parser.y"
                    { print_node("CompUnit"); }
#line 1573 "parser.tab.c"
    break;

  case 6: /* CompUnitItem: VOID IDENT FuncDefTail  */
#line 44 "parser.y"
                             { print_node("FuncDef"); }
#line 1579 "parser.tab.c"
    break;

  case 8: /* ExternalAfterIdent: FuncDefTail  */
#line 49 "parser.y"
                  { print_node("FuncDef"); }
#line 1585 "parser.tab.c"
    break;

  case 9: /* $@1: %empty  */
#line 50 "parser.y"
                 { print_node("VarDef"); }
#line 1591 "parser.tab.c"
    break;

  case 10: /* ExternalAfterIdent: VarDefRest $@1 VarDefMore ';'  */
#line 50 "parser.y"
                                                          { print_node("VarDecl"); }
#line 1597 "parser.tab.c"
    break;

  case 13: /* FuncLParen: '('  */
#line 59 "parser.y"
          { print_node("FuncType"); }
#line 1603 "parser.tab.c"
    break;

  case 16: /* ConstDecl: CONST BType ConstDefList ';'  */
#line 68 "parser.y"
                                   { print_node("ConstDecl"); }
#line 1609 "parser.tab.c"
    break;

  case 19: /* ConstDef: IDENT ConstDefDims '=' ConstInitVal  */
#line 77 "parser.y"
                                          { print_node("ConstDef"); }
#line 1615 "parser.tab.c"
    break;

  case 22: /* ConstInitVal: ConstExp  */
#line 86 "parser.y"
               { print_node("ConstInitVal"); }
#line 1621 "parser.tab.c"
    break;

  case 23: /* ConstInitVal: '{' '}'  */
#line 87 "parser.y"
              { print_node("ConstInitVal"); }
#line 1627 "parser.tab.c"
    break;

  case 24: /* ConstInitVal: '{' ConstInitValList '}'  */
#line 88 "parser.y"
                               { print_node("ConstInitVal"); }
#line 1633 "parser.tab.c"
    break;

  case 27: /* VarDecl: BType VarDef VarDefMore ';'  */
#line 97 "parser.y"
                                  { print_node("VarDecl"); }
#line 1639 "parser.tab.c"
    break;

  case 30: /* VarDef: IDENT VarDefRest  */
#line 106 "parser.y"
                       { print_node("VarDef"); }
#line 1645 "parser.tab.c"
    break;

  case 35: /* InitVal: Exp  */
#line 120 "parser.y"
          { print_node("InitVal"); }
#line 1651 "parser.tab.c"
    break;

  case 36: /* InitVal: '{' '}'  */
#line 121 "parser.y"
              { print_node("InitVal"); }
#line 1657 "parser.tab.c"
    break;

  case 37: /* InitVal: '{' InitValList '}'  */
#line 122 "parser.y"
                          { print_node("InitVal"); }
#line 1663 "parser.tab.c"
    break;

  case 42: /* FuncFParams: FuncFParamList  */
#line 136 "parser.y"
                     { print_node("FuncFParams"); }
#line 1669 "parser.tab.c"
    break;

  case 45: /* FuncFParam: BType IDENT FuncFParamTail  */
#line 145 "parser.y"
                                 { print_node("FuncFParam"); }
#line 1675 "parser.tab.c"
    break;

  case 50: /* Block: '{' '}'  */
#line 159 "parser.y"
              { print_node("Block"); }
#line 1681 "parser.tab.c"
    break;

  case 51: /* Block: '{' BlockItemList '}'  */
#line 160 "parser.y"
                            { print_node("Block"); }
#line 1687 "parser.tab.c"
    break;

  case 56: /* Stmt: LVal '=' Exp ';'  */
#line 174 "parser.y"
                       { print_node("Stmt"); }
#line 1693 "parser.tab.c"
    break;

  case 57: /* Stmt: ';'  */
#line 175 "parser.y"
          { print_node("Stmt"); }
#line 1699 "parser.tab.c"
    break;

  case 58: /* Stmt: Exp ';'  */
#line 176 "parser.y"
              { print_node("Stmt"); }
#line 1705 "parser.tab.c"
    break;

  case 59: /* Stmt: Block  */
#line 177 "parser.y"
            { print_node("Stmt"); }
#line 1711 "parser.tab.c"
    break;

  case 60: /* Stmt: IF '(' Cond ')' Stmt  */
#line 178 "parser.y"
                                                 { print_node("Stmt"); }
#line 1717 "parser.tab.c"
    break;

  case 61: /* Stmt: IF '(' Cond ')' Stmt ELSE Stmt  */
#line 179 "parser.y"
                                     { print_node("Stmt"); }
#line 1723 "parser.tab.c"
    break;

  case 62: /* Stmt: WHILE '(' Cond ')' Stmt  */
#line 180 "parser.y"
                              { print_node("Stmt"); }
#line 1729 "parser.tab.c"
    break;

  case 63: /* Stmt: BREAK ';'  */
#line 181 "parser.y"
                { print_node("Stmt"); }
#line 1735 "parser.tab.c"
    break;

  case 64: /* Stmt: CONTINUE ';'  */
#line 182 "parser.y"
                   { print_node("Stmt"); }
#line 1741 "parser.tab.c"
    break;

  case 65: /* Stmt: RETURN ';'  */
#line 183 "parser.y"
                 { print_node("Stmt"); }
#line 1747 "parser.tab.c"
    break;

  case 66: /* Stmt: RETURN Exp ';'  */
#line 184 "parser.y"
                     { print_node("Stmt"); }
#line 1753 "parser.tab.c"
    break;

  case 67: /* Exp: AddExp  */
#line 188 "parser.y"
             { print_node("Exp"); }
#line 1759 "parser.tab.c"
    break;

  case 68: /* Cond: LOrExp  */
#line 192 "parser.y"
             { print_node("Cond"); }
#line 1765 "parser.tab.c"
    break;

  case 69: /* LVal: IDENT LValDims  */
#line 196 "parser.y"
                     { print_node("LVal"); }
#line 1771 "parser.tab.c"
    break;

  case 72: /* PrimaryExp: '(' Exp ')'  */
#line 205 "parser.y"
                  { print_node("PrimaryExp"); }
#line 1777 "parser.tab.c"
    break;

  case 73: /* PrimaryExp: LVal  */
#line 206 "parser.y"
           { print_node("PrimaryExp"); }
#line 1783 "parser.tab.c"
    break;

  case 74: /* PrimaryExp: Number  */
#line 207 "parser.y"
             { print_node("PrimaryExp"); }
#line 1789 "parser.tab.c"
    break;

  case 75: /* Number: INT_CONST  */
#line 211 "parser.y"
                { print_node("Number"); }
#line 1795 "parser.tab.c"
    break;

  case 76: /* UnaryExp: PrimaryExp  */
#line 215 "parser.y"
                 { print_node("UnaryExp"); }
#line 1801 "parser.tab.c"
    break;

  case 77: /* UnaryExp: IDENT '(' ')'  */
#line 216 "parser.y"
                    { print_node("UnaryExp"); }
#line 1807 "parser.tab.c"
    break;

  case 78: /* UnaryExp: IDENT '(' FuncRParams ')'  */
#line 217 "parser.y"
                                { print_node("UnaryExp"); }
#line 1813 "parser.tab.c"
    break;

  case 79: /* UnaryExp: UnaryOp UnaryExp  */
#line 218 "parser.y"
                       { print_node("UnaryExp"); }
#line 1819 "parser.tab.c"
    break;

  case 80: /* UnaryOp: '+'  */
#line 222 "parser.y"
          { print_node("UnaryOp"); }
#line 1825 "parser.tab.c"
    break;

  case 81: /* UnaryOp: '-'  */
#line 223 "parser.y"
          { print_node("UnaryOp"); }
#line 1831 "parser.tab.c"
    break;

  case 82: /* UnaryOp: '!'  */
#line 224 "parser.y"
          { print_node("UnaryOp"); }
#line 1837 "parser.tab.c"
    break;

  case 83: /* FuncRParams: FuncRParamsList  */
#line 228 "parser.y"
                      { print_node("FuncRParams"); }
#line 1843 "parser.tab.c"
    break;

  case 86: /* MulExp: UnaryExp  */
#line 237 "parser.y"
               { print_node("MulExp"); }
#line 1849 "parser.tab.c"
    break;

  case 87: /* MulExp: MulExp '*' UnaryExp  */
#line 238 "parser.y"
                          { print_node("MulExp"); }
#line 1855 "parser.tab.c"
    break;

  case 88: /* MulExp: MulExp '/' UnaryExp  */
#line 239 "parser.y"
                          { print_node("MulExp"); }
#line 1861 "parser.tab.c"
    break;

  case 89: /* MulExp: MulExp '%' UnaryExp  */
#line 240 "parser.y"
                          { print_node("MulExp"); }
#line 1867 "parser.tab.c"
    break;

  case 90: /* AddExp: MulExp  */
#line 244 "parser.y"
             { print_node("AddExp"); }
#line 1873 "parser.tab.c"
    break;

  case 91: /* AddExp: AddExp '+' MulExp  */
#line 245 "parser.y"
                        { print_node("AddExp"); }
#line 1879 "parser.tab.c"
    break;

  case 92: /* AddExp: AddExp '-' MulExp  */
#line 246 "parser.y"
                        { print_node("AddExp"); }
#line 1885 "parser.tab.c"
    break;

  case 93: /* RelExp: AddExp  */
#line 250 "parser.y"
             { print_node("RelExp"); }
#line 1891 "parser.tab.c"
    break;

  case 94: /* RelExp: RelExp '<' AddExp  */
#line 251 "parser.y"
                        { print_node("RelExp"); }
#line 1897 "parser.tab.c"
    break;

  case 95: /* RelExp: RelExp '>' AddExp  */
#line 252 "parser.y"
                        { print_node("RelExp"); }
#line 1903 "parser.tab.c"
    break;

  case 96: /* RelExp: RelExp LE AddExp  */
#line 253 "parser.y"
                       { print_node("RelExp"); }
#line 1909 "parser.tab.c"
    break;

  case 97: /* RelExp: RelExp GE AddExp  */
#line 254 "parser.y"
                       { print_node("RelExp"); }
#line 1915 "parser.tab.c"
    break;

  case 98: /* EqExp: RelExp  */
#line 258 "parser.y"
             { print_node("EqExp"); }
#line 1921 "parser.tab.c"
    break;

  case 99: /* EqExp: EqExp EQ RelExp  */
#line 259 "parser.y"
                      { print_node("EqExp"); }
#line 1927 "parser.tab.c"
    break;

  case 100: /* EqExp: EqExp NEQ RelExp  */
#line 260 "parser.y"
                       { print_node("EqExp"); }
#line 1933 "parser.tab.c"
    break;

  case 101: /* LAndExp: EqExp  */
#line 264 "parser.y"
            { print_node("LAndExp"); }
#line 1939 "parser.tab.c"
    break;

  case 102: /* LAndExp: LAndExp AND EqExp  */
#line 265 "parser.y"
                        { print_node("LAndExp"); }
#line 1945 "parser.tab.c"
    break;

  case 103: /* LOrExp: LAndExp  */
#line 269 "parser.y"
              { print_node("LOrExp"); }
#line 1951 "parser.tab.c"
    break;

  case 104: /* LOrExp: LOrExp OR LAndExp  */
#line 270 "parser.y"
                        { print_node("LOrExp"); }
#line 1957 "parser.tab.c"
    break;

  case 105: /* ConstExp: AddExp  */
#line 274 "parser.y"
             { print_node("ConstExp"); }
#line 1963 "parser.tab.c"
    break;


#line 1967 "parser.tab.c"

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
      {
        yypcontext_t yyctx
          = {yyssp, yytoken};
        char const *yymsgp = YY_("syntax error");
        int yysyntax_error_status;
        yysyntax_error_status = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
        if (yysyntax_error_status == 0)
          yymsgp = yymsg;
        else if (yysyntax_error_status == -1)
          {
            if (yymsg != yymsgbuf)
              YYSTACK_FREE (yymsg);
            yymsg = YY_CAST (char *,
                             YYSTACK_ALLOC (YY_CAST (YYSIZE_T, yymsg_alloc)));
            if (yymsg)
              {
                yysyntax_error_status
                  = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
                yymsgp = yymsg;
              }
            else
              {
                yymsg = yymsgbuf;
                yymsg_alloc = sizeof yymsgbuf;
                yysyntax_error_status = YYENOMEM;
              }
          }
        yyerror (yymsgp);
        if (yysyntax_error_status == YYENOMEM)
          YYNOMEM;
      }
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
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
  return yyresult;
}

#line 277 "parser.y"


void yyerror(const char *message) {
    fprintf(stderr, "parse error at line %d: %s\n", yylineno, message);
}

int main(void) {
    int parse_result;

    yyin = fopen("testfile.txt", "r");
    if (yyin == NULL) {
        perror("failed to open testfile.txt");
        return 1;
    }

    g_output = fopen("output.txt", "w");
    if (g_output == NULL) {
        perror("failed to open output.txt");
        fclose(yyin);
        return 1;
    }

    parse_result = yyparse();

    fclose(g_output);
    fclose(yyin);
    return parse_result;
}
