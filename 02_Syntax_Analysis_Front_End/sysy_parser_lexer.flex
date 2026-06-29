%option noyywrap yylineno noinput nounput

%{
#include <stdio.h>
#include "generated_syntax_parser.h"

#ifndef DEBUG_TOKENS
#define DEBUG_TOKENS 0
#endif

#if DEBUG_TOKENS
#define TOKEN_DEBUG(name) fprintf(stderr, "%s %s\n", name, yytext)
#else
#define TOKEN_DEBUG(name) ((void)0)
#endif
%}

%x BLOCK_COMMENT

DIGIT      [0-9]
LETTER     [A-Za-z_]
IDENTIFIER {LETTER}({LETTER}|{DIGIT})*
INTCONST   0[xX][0-9a-fA-F]+|0[0-7]*|[1-9]{DIGIT}*
WS         [ \t\r\n\f\v]+

%%

"const"       { TOKEN_DEBUG("CONST"); return CONST; }
"int"         { TOKEN_DEBUG("INT"); return INT; }
"float"       { TOKEN_DEBUG("FLOAT"); return FLOAT; }
"void"        { TOKEN_DEBUG("VOID"); return VOID; }
"if"          { TOKEN_DEBUG("IF"); return IF; }
"else"        { TOKEN_DEBUG("ELSE"); return ELSE; }
"while"       { TOKEN_DEBUG("WHILE"); return WHILE; }
"break"       { TOKEN_DEBUG("BREAK"); return BREAK; }
"continue"    { TOKEN_DEBUG("CONTINUE"); return CONTINUE; }
"return"      { TOKEN_DEBUG("RETURN"); return RETURN; }

"&&"          { TOKEN_DEBUG("AND"); return AND; }
"||"          { TOKEN_DEBUG("OR"); return OR; }
"=="          { TOKEN_DEBUG("EQ"); return EQ; }
"!="          { TOKEN_DEBUG("NEQ"); return NEQ; }
"<="          { TOKEN_DEBUG("LE"); return LE; }
">="          { TOKEN_DEBUG("GE"); return GE; }

{IDENTIFIER}  { TOKEN_DEBUG("IDENT"); return IDENT; }
{INTCONST}    { TOKEN_DEBUG("INT_CONST"); return INT_CONST; }

"//"[^\n]*    { }
"/*"          { BEGIN(BLOCK_COMMENT); }
<BLOCK_COMMENT>"*/" { BEGIN(INITIAL); }
<BLOCK_COMMENT>\n   { }
<BLOCK_COMMENT>.    { }

{WS}          { }

"+"           { TOKEN_DEBUG("+"); return '+'; }
"-"           { TOKEN_DEBUG("-"); return '-'; }
"*"           { TOKEN_DEBUG("*"); return '*'; }
"/"           { TOKEN_DEBUG("/"); return '/'; }
"%"           { TOKEN_DEBUG("%"); return '%'; }
"="           { TOKEN_DEBUG("="); return '='; }
"!"           { TOKEN_DEBUG("!"); return '!'; }
"<"           { TOKEN_DEBUG("<"); return '<'; }
">"           { TOKEN_DEBUG(">"); return '>'; }
"("           { TOKEN_DEBUG("("); return '('; }
")"           { TOKEN_DEBUG(")"); return ')'; }
"["           { TOKEN_DEBUG("["); return '['; }
"]"           { TOKEN_DEBUG("]"); return ']'; }
"{"           { TOKEN_DEBUG("{"); return '{'; }
"}"           { TOKEN_DEBUG("}"); return '}'; }
";"           { TOKEN_DEBUG(";"); return ';'; }
","           { TOKEN_DEBUG(","); return ','; }

.             { return yytext[0]; }

%%
