#ifndef TOKENISER_H
#define TOKENISER_H

enum TOKEN {
    FEOF = 0,
    KEYWORD,
    ID,
    CHARCONST,
    STRINGCONST,
    NUMBER,
    ADDOP,
    MULOP,
    RELOP,
    ASSIGN,
    COLON,
    SEMICOLON,
    DOT,
    COMMA,
    RPARENT,
    LPARENT,
    RBRACKET,
    LBRACKET,
    NOT,
    UNKNOWN
};

extern "C" {
    TOKEN yylex();
    const char* YYText();
    int yylineno();
}

#endif