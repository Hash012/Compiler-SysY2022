%option noyywrap

%{
#include <stdio.h>
#include <stdlib.h>

FILE *fout;
%}

DIGIT [0-9]
LETTER [a-zA-Z_]
ID  {LETTER}({LETTER}|{DIGIT})*
INT_CONST ([1-9]{DIGIT}*|0[0-7]*|0[xX][0-9a-fA-F]+)
STR_CONST \"([^\"\\]|\\.)*\"
WS [ \t\n\r\f\v]+

%%

"const"     { fprintf(fout, "CONSTTK %s\n", yytext); }
"int" { fprintf(fout, "INTTK %s\n", yytext); }
"void"      { fprintf(fout, "VOIDTK %s\n", yytext); }
"if" { fprintf(fout, "IFTK %s\n", yytext); }
"else"      { fprintf(fout, "ELSETK %s\n", yytext); }
"while"     { fprintf(fout, "WHILETK %s\n", yytext); }
"break"     { fprintf(fout, "BREAKTK %s\n", yytext); }
"continue"  { fprintf(fout, "CONTINUETK %s\n", yytext); }
"return"    { fprintf(fout, "RETURNTK %s\n", yytext); }
"getint"    { fprintf(fout, "IDENFR %s\n", yytext); }
"printf"    { fprintf(fout, "PRINTFTK %s\n", yytext); }

"!="        { fprintf(fout, "NEQ %s\n", yytext); }
"=="        { fprintf(fout, "EQL %s\n", yytext); }
"<="        { fprintf(fout, "LEQ %s\n", yytext); }
">="        { fprintf(fout, "GEQ %s\n", yytext); }
"&&"        { fprintf(fout, "AND %s\n", yytext); }
"||"        { fprintf(fout, "OR %s\n", yytext); }

"+"         { fprintf(fout, "PLUS %s\n", yytext); }
"-"         { fprintf(fout, "MINU %s\n", yytext); }
"*"         { fprintf(fout, "MULT %s\n", yytext); }
"/"         { fprintf(fout, "DIV %s\n", yytext); }
"%"         { fprintf(fout, "MOD %s\n", yytext); }
"="         { fprintf(fout, "ASSIGN %s\n", yytext); }
"!"         { fprintf(fout, "NOT %s\n", yytext); }
"<"         { fprintf(fout, "LSS %s\n", yytext); }
">"         { fprintf(fout, "GRE %s\n", yytext); }
"("         { fprintf(fout, "LPARENT %s\n", yytext); }
")"         { fprintf(fout, "RPARENT %s\n", yytext); }
"["         { fprintf(fout, "LBRACK %s\n", yytext); }
"]"         { fprintf(fout, "RBRACK %s\n", yytext); }
"{"         { fprintf(fout, "LBRACE %s\n", yytext); }
"}"         { fprintf(fout, "RBRACE %s\n", yytext); }
";"         { fprintf(fout, "SEMICN %s\n", yytext); }
","         { fprintf(fout, "COMMA %s\n", yytext); }

{ID}        { fprintf(fout, "IDENFR %s\n", yytext); }
{INT_CONST} { fprintf(fout, "INTCON %s\n", yytext); }
{STR_CONST} { fprintf(fout, "STRCON %s\n", yytext); }

{WS}        { }
"//".* { }
"/*"        {
                int c;
                while ((c = input()) != 0) {
                    if (c == '*') {
                        while ((c = input()) == '*') ;
                        if (c == '/') break;
                    }
                }
            }

.           { }

%%

int main() {
    yyin = fopen("testfile.txt", "r");
    if (!yyin) return 1;
    fout = fopen("output.txt", "w");
    if (!fout) {
        fclose(yyin);
        return 1;
    }
    
    yylex();
    
    fclose(yyin);
    fclose(fout);
    return 0;
}