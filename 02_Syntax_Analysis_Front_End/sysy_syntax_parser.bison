%{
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
%}

%define parse.error verbose

%token CONST INT FLOAT VOID IF ELSE WHILE BREAK CONTINUE RETURN
%token IDENT INT_CONST
%token OR AND EQ NEQ LE GE

%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%start CompUnit

%%

CompUnit
    : CompUnitItems { print_node("CompUnit"); }
    ;

CompUnitItems
    : CompUnitItem
    | CompUnitItems CompUnitItem
    ;

CompUnitItem
    : ConstDecl
    | VOID IDENT FuncDefTail { print_node("FuncDef"); }
    | BType IDENT ExternalAfterIdent
    ;

ExternalAfterIdent
    : FuncDefTail { print_node("FuncDef"); }
    | VarDefRest { print_node("VarDef"); } VarDefMore ';' { print_node("VarDecl"); }
    ;

FuncDefTail
    : FuncLParen ')' Block
    | FuncLParen FuncFParams ')' Block
    ;

FuncLParen
    : '(' { print_node("FuncType"); }
    ;

Decl
    : ConstDecl
    | VarDecl
    ;

ConstDecl
    : CONST BType ConstDefList ';' { print_node("ConstDecl"); }
    ;

ConstDefList
    : ConstDef
    | ConstDefList ',' ConstDef
    ;

ConstDef
    : IDENT ConstDefDims '=' ConstInitVal { print_node("ConstDef"); }
    ;

ConstDefDims
    :
    | ConstDefDims '[' ConstExp ']'
    ;

ConstInitVal
    : ConstExp { print_node("ConstInitVal"); }
    | '{' '}' { print_node("ConstInitVal"); }
    | '{' ConstInitValList '}' { print_node("ConstInitVal"); }
    ;

ConstInitValList
    : ConstInitVal
    | ConstInitValList ',' ConstInitVal
    ;

VarDecl
    : BType VarDef VarDefMore ';' { print_node("VarDecl"); }
    ;

VarDefMore
    :
    | VarDefMore ',' VarDef
    ;

VarDef
    : IDENT VarDefRest { print_node("VarDef"); }
    ;

VarDefRest
    : VarDefDims
    | VarDefDims '=' InitVal
    ;

VarDefDims
    :
    | VarDefDims '[' ConstExp ']'
    ;

InitVal
    : Exp { print_node("InitVal"); }
    | '{' '}' { print_node("InitVal"); }
    | '{' InitValList '}' { print_node("InitVal"); }
    ;

InitValList
    : InitVal
    | InitValList ',' InitVal
    ;

BType
    : INT
    | FLOAT
    ;

FuncFParams
    : FuncFParamList { print_node("FuncFParams"); }
    ;

FuncFParamList
    : FuncFParam
    | FuncFParamList ',' FuncFParam
    ;

FuncFParam
    : BType IDENT FuncFParamTail { print_node("FuncFParam"); }
    ;

FuncFParamTail
    :
    | '[' ']' FuncFParamDims
    ;

FuncFParamDims
    :
    | FuncFParamDims '[' Exp ']'
    ;

Block
    : '{' '}' { print_node("Block"); }
    | '{' BlockItemList '}' { print_node("Block"); }
    ;

BlockItemList
    : BlockItem
    | BlockItemList BlockItem
    ;

BlockItem
    : Decl
    | Stmt
    ;

Stmt
    : LVal '=' Exp ';' { print_node("Stmt"); }
    | ';' { print_node("Stmt"); }
    | Exp ';' { print_node("Stmt"); }
    | Block { print_node("Stmt"); }
    | IF '(' Cond ')' Stmt %prec LOWER_THAN_ELSE { print_node("Stmt"); }
    | IF '(' Cond ')' Stmt ELSE Stmt { print_node("Stmt"); }
    | WHILE '(' Cond ')' Stmt { print_node("Stmt"); }
    | BREAK ';' { print_node("Stmt"); }
    | CONTINUE ';' { print_node("Stmt"); }
    | RETURN ';' { print_node("Stmt"); }
    | RETURN Exp ';' { print_node("Stmt"); }
    ;

Exp
    : AddExp { print_node("Exp"); }
    ;

Cond
    : LOrExp { print_node("Cond"); }
    ;

LVal
    : IDENT LValDims { print_node("LVal"); }
    ;

LValDims
    :
    | LValDims '[' Exp ']'
    ;

PrimaryExp
    : '(' Exp ')' { print_node("PrimaryExp"); }
    | LVal { print_node("PrimaryExp"); }
    | Number { print_node("PrimaryExp"); }
    ;

Number
    : INT_CONST { print_node("Number"); }
    ;

UnaryExp
    : PrimaryExp { print_node("UnaryExp"); }
    | IDENT '(' ')' { print_node("UnaryExp"); }
    | IDENT '(' FuncRParams ')' { print_node("UnaryExp"); }
    | UnaryOp UnaryExp { print_node("UnaryExp"); }
    ;

UnaryOp
    : '+' { print_node("UnaryOp"); }
    | '-' { print_node("UnaryOp"); }
    | '!' { print_node("UnaryOp"); }
    ;

FuncRParams
    : FuncRParamsList { print_node("FuncRParams"); }
    ;

FuncRParamsList
    : Exp
    | FuncRParamsList ',' Exp
    ;

MulExp
    : UnaryExp { print_node("MulExp"); }
    | MulExp '*' UnaryExp { print_node("MulExp"); }
    | MulExp '/' UnaryExp { print_node("MulExp"); }
    | MulExp '%' UnaryExp { print_node("MulExp"); }
    ;

AddExp
    : MulExp { print_node("AddExp"); }
    | AddExp '+' MulExp { print_node("AddExp"); }
    | AddExp '-' MulExp { print_node("AddExp"); }
    ;

RelExp
    : AddExp { print_node("RelExp"); }
    | RelExp '<' AddExp { print_node("RelExp"); }
    | RelExp '>' AddExp { print_node("RelExp"); }
    | RelExp LE AddExp { print_node("RelExp"); }
    | RelExp GE AddExp { print_node("RelExp"); }
    ;

EqExp
    : RelExp { print_node("EqExp"); }
    | EqExp EQ RelExp { print_node("EqExp"); }
    | EqExp NEQ RelExp { print_node("EqExp"); }
    ;

LAndExp
    : EqExp { print_node("LAndExp"); }
    | LAndExp AND EqExp { print_node("LAndExp"); }
    ;

LOrExp
    : LAndExp { print_node("LOrExp"); }
    | LOrExp OR LAndExp { print_node("LOrExp"); }
    ;

ConstExp
    : AddExp { print_node("ConstExp"); }
    ;

%%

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
