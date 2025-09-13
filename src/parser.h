#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "token.h"

typedef struct {
    Token* tokens;
    int current;
    int token_count;
} Parser;

void init_parser(Parser* parser, Token* tokens, int count);
Stmt** parse(Parser* parser, int* stmt_count);

#endif
