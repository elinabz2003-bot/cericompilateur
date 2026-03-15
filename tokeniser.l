%{
#include "tokeniser.h"
#include <iostream>
using namespace std;
%}

%option noyywrap
%option c++
%option yylineno

alpha       [A-Za-z]
digit       [0-9]
ws          [ \t\n\r]+

charconst   \'\\?.\'
stringconst \"([^\\\"]|\\.)*\"
id          {alpha}({alpha}|{digit})*
keyword     (DISPLAY|IF|THEN|ELSE|BEGIN|END|FOR|TO|DOWNTO|WHILE|DO|VAR|INTEGER|BOOLEAN|CHAR|DOUBLE|CASE|OF)

addop       (\+|\-|\|\|)
mulop       (\*|\/|%|\&\&)
relop       (==|!=|<=|>=|<|>)
float       {digit}+"."{digit}+
integer     {digit}+
unknown     [^A-Za-z0-9 \n\r\t\(\)\<\>\=\!\%\&\|\-\;\.\:\[\]\"']+

%%

"(*"    {
    int c;
    while ((c = yyinput()) != 0) {
        if (c == '*') {
            if ((c = yyinput()) == ')') break;
            else unput(c);
        }
    }
}

{keyword}       return KEYWORD;
{id}            return ID;
{charconst}     return CHARCONST;
{stringconst}   return STRINGCONST;
{float}         return NUMBER;
{integer}       return NUMBER;
{addop}         return ADDOP;
{mulop}         return MULOP;
{relop}         return RELOP;

":="            return ASSIGN;
":"             return COLON;
";"             return SEMICOLON;
"."             return DOT;
","             return COMMA;
"("             return RPARENT;
")"             return LPARENT;
"["             return RBRACKET;
"]"             return LBRACKET;
"!"             return NOT;

{ws}            { /* skip white space */ }

<<EOF>>         return FEOF;
{unknown}       return UNKNOWN;

%%
