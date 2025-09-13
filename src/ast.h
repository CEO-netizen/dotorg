#ifndef AST_H
#define AST_H

#include "token.h"

// Forward declarations
typedef struct Expr Expr;
typedef struct Stmt Stmt;

// Expressions
typedef enum {
    EXPR_BINARY,
    EXPR_UNARY,
    EXPR_LITERAL,
    EXPR_VARIABLE,
    EXPR_ASSIGN,
    EXPR_CALL
} ExprType;

typedef struct {
    Expr* left;
    Token operator;
    Expr* right;
} BinaryExpr;

typedef struct {
    Token operator;
    Expr* right;
} UnaryExpr;

typedef struct {
    Token value;
} LiteralExpr;

typedef struct {
    Token name;
} VariableExpr;

typedef struct {
    Token name;
    Expr* value;
} AssignExpr;

typedef struct {
    Expr* callee;
    Token paren;
    Expr** arguments;
    int arg_count;
} CallExpr;

struct Expr {
    ExprType type;
    union {
        BinaryExpr binary;
        UnaryExpr unary;
        LiteralExpr literal;
        VariableExpr variable;
        AssignExpr assign;
        CallExpr call;
    } as;
};

// Statements
typedef enum {
    STMT_EXPRESSION,
    STMT_PRINT,
    STMT_VAR_DECL,
    STMT_BLOCK,
    STMT_IF,
    STMT_WHILE,
    STMT_FUNCTION,
    STMT_RETURN,
    STMT_GUI_WINDOW,
    STMT_GUI_BUTTON,
    STMT_GUI_LABEL,
    STMT_START_TIMER,
    STMT_HELP
} StmtType;

typedef struct {
    Expr* expression;
} ExpressionStmt;

typedef struct {
    Expr* expression;
} PrintStmt;

typedef struct {
    Token name;
    Expr* initializer;
} VarDeclStmt;

typedef struct {
    Stmt** statements;
    int count;
} BlockStmt;

typedef struct {
    Expr* condition;
    Stmt* then_branch;
    Stmt* else_branch;
} IfStmt;

typedef struct {
    Expr* condition;
    Stmt* body;
} WhileStmt;

typedef struct {
    Token name;
    Token* params;
    int param_count;
    Stmt* body;
} FunctionStmt;

typedef struct {
    Token keyword;
    Expr* value;
} ReturnStmt;

typedef struct {
    Token title;
} GuiWindowStmt;

typedef struct {
    Token text;
    Token on_click;
} GuiButtonStmt;

typedef struct {
    Token text;
} GuiLabelStmt;

typedef struct {
} HelpStmt;

typedef struct {
    Token func_name;
    Token duration;
} StartTimerStmt;

struct Stmt {
    StmtType type;
    union {
        ExpressionStmt expression;
        PrintStmt print;
        VarDeclStmt var_decl;
        BlockStmt block;
        IfStmt if_stmt;
        WhileStmt while_stmt;
        FunctionStmt function;
        ReturnStmt return_stmt;
        GuiWindowStmt gui_window;
        GuiButtonStmt gui_button;
        GuiLabelStmt gui_label;
        StartTimerStmt start_timer;
        HelpStmt help;
    } as;
};

#endif
