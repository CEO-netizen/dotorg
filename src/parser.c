#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "parser.h"
#include "ast.h"

void init_parser(Parser* parser, Token* tokens, int count) {
    parser->tokens = tokens;
    parser->current = 0;
    parser->token_count = count;
}

static Token* peek(Parser* parser) {
    return &parser->tokens[parser->current];
}

static Token* previous(Parser* parser) {
    return &parser->tokens[parser->current - 1];
}

static bool is_at_end(Parser* parser) {
    return peek(parser)->type == TOKEN_EOF;
}

static Token* advance(Parser* parser) {
    if (!is_at_end(parser)) parser->current++;
    return previous(parser);
}

static bool check(Parser* parser, TokenType type) {
    if (is_at_end(parser)) return false;
    return peek(parser)->type == type;
}

static bool match(Parser* parser, TokenType type) {
    if (check(parser, type)) {
        advance(parser);
        return true;
    }
    return false;
}

static Expr* expression(Parser* parser);
static Stmt* declaration(Parser* parser);
static Stmt* statement(Parser* parser);

static Expr* primary(Parser* parser) {
    if (match(parser, TOKEN_FALSE)) {
        Expr* expr = malloc(sizeof(Expr));
        expr->type = EXPR_LITERAL;
        expr->as.literal.value = *previous(parser);
        return expr;
    }
    if (match(parser, TOKEN_TRUE)) {
        Expr* expr = malloc(sizeof(Expr));
        expr->type = EXPR_LITERAL;
        expr->as.literal.value = *previous(parser);
        return expr;
    }
    if (match(parser, TOKEN_NIL)) {
        Expr* expr = malloc(sizeof(Expr));
        expr->type = EXPR_LITERAL;
        expr->as.literal.value = *previous(parser);
        return expr;
    }
    if (match(parser, TOKEN_NUMBER) || match(parser, TOKEN_STRING)) {
        Expr* expr = malloc(sizeof(Expr));
        expr->type = EXPR_LITERAL;
        expr->as.literal.value = *previous(parser);
        return expr;
    }
    if (match(parser, TOKEN_IDENTIFIER)) {
        Expr* expr = malloc(sizeof(Expr));
        expr->type = EXPR_VARIABLE;
        expr->as.variable.name = *previous(parser);
        return expr;
    }
    if (match(parser, TOKEN_LEFT_PAREN)) {
        Expr* expr = expression(parser);
        // consume right paren
        if (!match(parser, TOKEN_RIGHT_PAREN)) {
            // error
        }
        return expr;
    }
    // error
    return NULL;
}

static Expr* call(Parser* parser) {
    Expr* expr = primary(parser);
    while (true) {
        if (match(parser, TOKEN_LEFT_PAREN)) {
            Expr** arguments = NULL;
            int arg_count = 0;
            if (!check(parser, TOKEN_RIGHT_PAREN)) {
                do {
                    arg_count++;
                    arguments = realloc(arguments, sizeof(Expr*) * arg_count);
                    arguments[arg_count - 1] = expression(parser);
                } while (match(parser, TOKEN_COMMA));
            }
            Token paren = *advance(parser); // right paren
            Expr* call_expr = malloc(sizeof(Expr));
            call_expr->type = EXPR_CALL;
            call_expr->as.call.callee = expr;
            call_expr->as.call.paren = paren;
            call_expr->as.call.arguments = arguments;
            call_expr->as.call.arg_count = arg_count;
            expr = call_expr;
        } else {
            break;
        }
    }
    return expr;
}

static Expr* unary(Parser* parser) {
    if (match(parser, TOKEN_BANG) || match(parser, TOKEN_MINUS)) {
        Token operator = *previous(parser);
        Expr* right = unary(parser);
        Expr* expr = malloc(sizeof(Expr));
        expr->type = EXPR_UNARY;
        expr->as.unary.operator = operator;
        expr->as.unary.right = right;
        return expr;
    }
    return call(parser);
}

static Expr* factor(Parser* parser) {
    Expr* expr = unary(parser);
    while (match(parser, TOKEN_SLASH) || match(parser, TOKEN_STAR)) {
        Token operator = *previous(parser);
        Expr* right = unary(parser);
        Expr* binary = malloc(sizeof(Expr));
        binary->type = EXPR_BINARY;
        binary->as.binary.left = expr;
        binary->as.binary.operator = operator;
        binary->as.binary.right = right;
        expr = binary;
    }
    return expr;
}

static Expr* term(Parser* parser) {
    Expr* expr = factor(parser);
    while (match(parser, TOKEN_MINUS) || match(parser, TOKEN_PLUS)) {
        Token operator = *previous(parser);
        Expr* right = factor(parser);
        Expr* binary = malloc(sizeof(Expr));
        binary->type = EXPR_BINARY;
        binary->as.binary.left = expr;
        binary->as.binary.operator = operator;
        binary->as.binary.right = right;
        expr = binary;
    }
    return expr;
}

static Expr* comparison(Parser* parser) {
    Expr* expr = term(parser);
    while (match(parser, TOKEN_GREATER) || match(parser, TOKEN_GREATER_EQUAL) ||
           match(parser, TOKEN_LESS) || match(parser, TOKEN_LESS_EQUAL)) {
        Token operator = *previous(parser);
        Expr* right = term(parser);
        Expr* binary = malloc(sizeof(Expr));
        binary->type = EXPR_BINARY;
        binary->as.binary.left = expr;
        binary->as.binary.operator = operator;
        binary->as.binary.right = right;
        expr = binary;
    }
    return expr;
}

static Expr* equality(Parser* parser) {
    Expr* expr = comparison(parser);
    while (match(parser, TOKEN_BANG_EQUAL) || match(parser, TOKEN_EQUAL_EQUAL)) {
        Token operator = *previous(parser);
        Expr* right = comparison(parser);
        Expr* binary = malloc(sizeof(Expr));
        binary->type = EXPR_BINARY;
        binary->as.binary.left = expr;
        binary->as.binary.operator = operator;
        binary->as.binary.right = right;
        expr = binary;
    }
    return expr;
}

static Expr* assignment(Parser* parser) {
    Expr* expr = equality(parser);
    if (match(parser, TOKEN_EQUAL)) {
        Token equals = *previous(parser);
        Expr* value = assignment(parser);
        if (expr->type == EXPR_VARIABLE) {
            Expr* assign = malloc(sizeof(Expr));
            assign->type = EXPR_ASSIGN;
            assign->as.assign.name = expr->as.variable.name;
            assign->as.assign.value = value;
            return assign;
        }
        // error
    }
    return expr;
}

static Expr* expression(Parser* parser) {
    return assignment(parser);
}

static Stmt* print_statement(Parser* parser) {
    Expr* value = expression(parser);
    // consume semicolon
    match(parser, TOKEN_SEMICOLON);
    Stmt* stmt = malloc(sizeof(Stmt));
    stmt->type = STMT_PRINT;
    stmt->as.print.expression = value;
    return stmt;
}

static Stmt* expression_statement(Parser* parser) {
    Expr* expr = expression(parser);
    match(parser, TOKEN_SEMICOLON);
    Stmt* stmt = malloc(sizeof(Stmt));
    stmt->type = STMT_EXPRESSION;
    stmt->as.expression.expression = expr;
    return stmt;
}

static Stmt* block(Parser* parser) {
    Stmt** statements = NULL;
    int count = 0;
    while (!check(parser, TOKEN_RIGHT_BRACE) && !is_at_end(parser)) {
        count++;
        statements = realloc(statements, sizeof(Stmt*) * count);
        statements[count - 1] = declaration(parser);
    }
    advance(parser); // right brace
    Stmt* stmt = malloc(sizeof(Stmt));
    stmt->type = STMT_BLOCK;
    stmt->as.block.statements = statements;
    stmt->as.block.count = count;
    return stmt;
}

static Stmt* if_statement(Parser* parser) {
    match(parser, TOKEN_LEFT_PAREN);
    Expr* condition = expression(parser);
    match(parser, TOKEN_RIGHT_PAREN);
    Stmt* then_branch = statement(parser);
    Stmt* else_branch = NULL;
    if (match(parser, TOKEN_ELSE)) {
        else_branch = statement(parser);
    }
    Stmt* stmt = malloc(sizeof(Stmt));
    stmt->type = STMT_IF;
    stmt->as.if_stmt.condition = condition;
    stmt->as.if_stmt.then_branch = then_branch;
    stmt->as.if_stmt.else_branch = else_branch;
    return stmt;
}

static Stmt* while_statement(Parser* parser) {
    match(parser, TOKEN_LEFT_PAREN);
    Expr* condition = expression(parser);
    match(parser, TOKEN_RIGHT_PAREN);
    Stmt* body = statement(parser);
    Stmt* stmt = malloc(sizeof(Stmt));
    stmt->type = STMT_WHILE;
    stmt->as.while_stmt.condition = condition;
    stmt->as.while_stmt.body = body;
    return stmt;
}

static Stmt* return_statement(Parser* parser) {
    Token keyword = *previous(parser);
    Expr* value = NULL;
    if (!check(parser, TOKEN_SEMICOLON)) {
        value = expression(parser);
    }
    match(parser, TOKEN_SEMICOLON);
    Stmt* stmt = malloc(sizeof(Stmt));
    stmt->type = STMT_RETURN;
    stmt->as.return_stmt.keyword = keyword;
    stmt->as.return_stmt.value = value;
    return stmt;
}

static Stmt* gui_window_statement(Parser* parser) {
    Token title = *advance(parser); // string
    match(parser, TOKEN_SEMICOLON);
    Stmt* stmt = malloc(sizeof(Stmt));
    stmt->type = STMT_GUI_WINDOW;
    stmt->as.gui_window.title = title;
    return stmt;
}

static Stmt* gui_button_statement(Parser* parser) {
    Token text = *advance(parser); // string
    Token on_click = {TOKEN_EOF, NULL, 0, 0}; // default
    if (match(parser, TOKEN_IDENTIFIER) && strncmp(previous(parser)->start, "on_click", previous(parser)->length) == 0 && previous(parser)->length == 8) {
        on_click = *advance(parser); // identifier
    }
    match(parser, TOKEN_SEMICOLON);
    Stmt* stmt = malloc(sizeof(Stmt));
    stmt->type = STMT_GUI_BUTTON;
    stmt->as.gui_button.text = text;
    stmt->as.gui_button.on_click = on_click;
    return stmt;
}

static Stmt* gui_label_statement(Parser* parser) {
    Token text = *advance(parser); // string
    match(parser, TOKEN_SEMICOLON);
    Stmt* stmt = malloc(sizeof(Stmt));
    stmt->type = STMT_GUI_LABEL;
    stmt->as.gui_label.text = text;
    return stmt;
}

static Stmt* start_timer_statement(Parser* parser) {
    Token func_name = *advance(parser); // identifier
    Token duration = *advance(parser); // number
    match(parser, TOKEN_SEMICOLON);
    Stmt* stmt = malloc(sizeof(Stmt));
    stmt->type = STMT_START_TIMER;
    stmt->as.start_timer.func_name = func_name;
    stmt->as.start_timer.duration = duration;
    return stmt;
}

static Stmt* statement(Parser* parser) {
    if (match(parser, TOKEN_PRINT)) return print_statement(parser);
    if (match(parser, TOKEN_LEFT_BRACE)) return block(parser);
    if (match(parser, TOKEN_IF)) return if_statement(parser);
    if (match(parser, TOKEN_WHILE)) return while_statement(parser);
    if (match(parser, TOKEN_RETURN)) return return_statement(parser);
    if (match(parser, TOKEN_WINDOW)) return gui_window_statement(parser);
    if (match(parser, TOKEN_BUTTON)) return gui_button_statement(parser);
    if (match(parser, TOKEN_LABEL)) return gui_label_statement(parser);
    if (match(parser, TOKEN_START_TIMER)) return start_timer_statement(parser);
    if (match(parser, TOKEN_HELP)) {
        Stmt* stmt = malloc(sizeof(Stmt));
        stmt->type = STMT_HELP;
        return stmt;
    }
    return expression_statement(parser);
}

static Stmt* var_declaration(Parser* parser) {
    Token name = *advance(parser); // identifier
    Expr* initializer = NULL;
    if (match(parser, TOKEN_EQUAL)) {
        initializer = expression(parser);
    }
    match(parser, TOKEN_SEMICOLON);
    Stmt* stmt = malloc(sizeof(Stmt));
    stmt->type = STMT_VAR_DECL;
    stmt->as.var_decl.name = name;
    stmt->as.var_decl.initializer = initializer;
    return stmt;
}

static Stmt* function(Parser* parser, Token name) {
    match(parser, TOKEN_LEFT_PAREN);
    Token* params = NULL;
    int param_count = 0;
    if (!check(parser, TOKEN_RIGHT_PAREN)) {
        do {
            param_count++;
            params = realloc(params, sizeof(Token) * param_count);
            params[param_count - 1] = *advance(parser); // identifier
        } while (match(parser, TOKEN_COMMA));
    }
    match(parser, TOKEN_RIGHT_PAREN);
    match(parser, TOKEN_LEFT_BRACE);
    Stmt* body = block(parser);
    Stmt* stmt = malloc(sizeof(Stmt));
    stmt->type = STMT_FUNCTION;
    stmt->as.function.name = name;
    stmt->as.function.params = params;
    stmt->as.function.param_count = param_count;
    stmt->as.function.body = body;
    return stmt;
}

static Stmt* declaration(Parser* parser) {
    if (match(parser, TOKEN_VAR)) return var_declaration(parser);
    if (match(parser, TOKEN_FUN)) {
        Token name = *advance(parser); // identifier
        return function(parser, name);
    }
    return statement(parser);
}

Stmt** parse(Parser* parser, int* stmt_count) {
    Stmt** statements = NULL;
    *stmt_count = 0;
    while (!is_at_end(parser)) {
        (*stmt_count)++;
        statements = realloc(statements, sizeof(Stmt*) * *stmt_count);
        statements[*stmt_count - 1] = declaration(parser);
    }
    return statements;
}
