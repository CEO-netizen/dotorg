#ifndef INTERPRETER_H
#define INTERPRETER_H

#include "ast.h"

typedef enum {
    VAL_NIL,
    VAL_BOOL,
    VAL_NUMBER,
    VAL_STRING
} ValueType;

typedef struct {
    ValueType type;
    union {
        bool boolean;
        double number;
        char* string;
    } as;
} Value;

typedef struct {
    char* keys[100];
    Value values[100];
    int count;
} Environment;

void init_environment(Environment* env);
Value* get_environment(Environment* env, const char* name);
void set_environment(Environment* env, const char* name, Value value);

typedef struct {
    char* name;
    Token* params;
    int param_count;
    Stmt* body;
} Function;

typedef struct {
    Environment* environment;
    Function* functions;
    int function_count;
    char* on_click_func_name;
    char* timer_func_name;
    int timer_interval;
} Interpreter;

void init_interpreter(Interpreter* interpreter);
void interpret(Interpreter* interpreter, Stmt** statements, int count);

#endif
