#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "interpreter.h"
#include "ast.h"

#include <gtk/gtk.h>

static GtkWidget* window = NULL;
static GtkWidget* button = NULL;
static GtkWidget* label = NULL;

void init_environment(Environment* env) {
    env->count = 0;
}

Value* get_environment(Environment* env, const char* name) {
    for (int i = 0; i < env->count; i++) {
        if (strcmp(env->keys[i], name) == 0) {
            return &env->values[i];
        }
    }
    return NULL;
}

void set_environment(Environment* env, const char* name, Value value) {
    for (int i = 0; i < env->count; i++) {
        if (strcmp(env->keys[i], name) == 0) {
            env->values[i] = value;
            return;
        }
    }
    // add new
    env->keys[env->count] = strdup(name);
    env->values[env->count] = value;
    env->count++;
}

void init_interpreter(Interpreter* interpreter) {
    interpreter->environment = malloc(sizeof(Environment));
    init_environment(interpreter->environment);
    interpreter->functions = NULL;
    interpreter->function_count = 0;
    interpreter->on_click_func_name = NULL;
}

static Function* find_function(Interpreter* interpreter, const char* name) {
    for (int i = 0; i < interpreter->function_count; i++) {
        if (strcmp(interpreter->functions[i].name, name) == 0) {
            return &interpreter->functions[i];
        }
    }
    return NULL;
}

static Value evaluate_expr(Interpreter* interpreter, Expr* expr);
static void execute_stmt(Interpreter* interpreter, Stmt* stmt);

static Value make_nil() {
    Value v;
    v.type = VAL_NIL;
    return v;
}

static Value make_bool(bool b) {
    Value v;
    v.type = VAL_BOOL;
    v.as.boolean = b;
    return v;
}

static Value make_number(double n) {
    Value v;
    v.type = VAL_NUMBER;
    v.as.number = n;
    return v;
}

static Value make_string(const char* s) {
    Value v;
    v.type = VAL_STRING;
    v.as.string = strdup(s);
    return v;
}

static bool is_truthy(Value v) {
    switch (v.type) {
        case VAL_NIL: return false;
        case VAL_BOOL: return v.as.boolean;
        case VAL_NUMBER: return v.as.number != 0;
        case VAL_STRING: return strlen(v.as.string) > 0;
    }
    return false;
}

static Value evaluate_binary(Interpreter* interpreter, Expr* expr) {
    Value left = evaluate_expr(interpreter, expr->as.binary.left);
    Value right = evaluate_expr(interpreter, expr->as.binary.right);
    Token op = expr->as.binary.operator;
    switch (op.type) {
        case TOKEN_PLUS:
            if (left.type == VAL_NUMBER && right.type == VAL_NUMBER) {
                return make_number(left.as.number + right.as.number);
            }
            if (left.type == VAL_STRING && right.type == VAL_STRING) {
                char* concat = malloc(strlen(left.as.string) + strlen(right.as.string) + 1);
                strcpy(concat, left.as.string);
                strcat(concat, right.as.string);
                return make_string(concat);
            }
            if (left.type == VAL_STRING && right.type == VAL_NUMBER) {
                char num_str[32];
                sprintf(num_str, "%g", right.as.number);
                char* concat = malloc(strlen(left.as.string) + strlen(num_str) + 1);
                strcpy(concat, left.as.string);
                strcat(concat, num_str);
                return make_string(concat);
            }
            break;
        case TOKEN_MINUS:
            if (left.type == VAL_NUMBER && right.type == VAL_NUMBER) {
                return make_number(left.as.number - right.as.number);
            }
            break;
        case TOKEN_STAR:
            if (left.type == VAL_NUMBER && right.type == VAL_NUMBER) {
                return make_number(left.as.number * right.as.number);
            }
            break;
        case TOKEN_SLASH:
            if (left.type == VAL_NUMBER && right.type == VAL_NUMBER) {
                return make_number(left.as.number / right.as.number);
            }
            break;
        case TOKEN_EQUAL_EQUAL:
            return make_bool(left.type == right.type &&
                             ((left.type == VAL_NIL) ||
                              (left.type == VAL_BOOL && left.as.boolean == right.as.boolean) ||
                              (left.type == VAL_NUMBER && left.as.number == right.as.number) ||
                              (left.type == VAL_STRING && strcmp(left.as.string, right.as.string) == 0)));
        case TOKEN_BANG_EQUAL:
            return make_bool(!is_truthy(evaluate_binary(interpreter, expr))); // hack
        case TOKEN_GREATER:
            if (left.type == VAL_NUMBER && right.type == VAL_NUMBER) {
                return make_bool(left.as.number > right.as.number);
            }
            break;
        case TOKEN_GREATER_EQUAL:
            if (left.type == VAL_NUMBER && right.type == VAL_NUMBER) {
                return make_bool(left.as.number >= right.as.number);
            }
            break;
        case TOKEN_LESS:
            if (left.type == VAL_NUMBER && right.type == VAL_NUMBER) {
                return make_bool(left.as.number < right.as.number);
            }
            break;
        case TOKEN_LESS_EQUAL:
            if (left.type == VAL_NUMBER && right.type == VAL_NUMBER) {
                return make_bool(left.as.number <= right.as.number);
            }
            break;
    }
    return make_nil(); // error
}

static Value evaluate_unary(Interpreter* interpreter, Expr* expr) {
    Value right = evaluate_expr(interpreter, expr->as.unary.right);
    switch (expr->as.unary.operator.type) {
        case TOKEN_MINUS:
            if (right.type == VAL_NUMBER) {
                return make_number(-right.as.number);
            }
            break;
        case TOKEN_BANG:
            return make_bool(!is_truthy(right));
    }
    return make_nil();
}

static Value evaluate_literal(Interpreter* interpreter, Expr* expr) {
    Token token = expr->as.literal.value;
    switch (token.type) {
        case TOKEN_FALSE: return make_bool(false);
        case TOKEN_TRUE: return make_bool(true);
        case TOKEN_NIL: return make_nil();
        case TOKEN_NUMBER: return make_number(atof(token.start)); // assume
        case TOKEN_STRING: {
            char* str = malloc(token.length - 1);
            strncpy(str, token.start + 1, token.length - 2);
            str[token.length - 2] = '\0';
            return make_string(str);
        }
    }
    return make_nil();
}

static Value evaluate_variable(Interpreter* interpreter, Expr* expr) {
    Value* val = get_environment(interpreter->environment, expr->as.variable.name.start);
    if (val) return *val;
    return make_nil(); // error
}

static Value evaluate_assign(Interpreter* interpreter, Expr* expr) {
    Value value = evaluate_expr(interpreter, expr->as.assign.value);
    set_environment(interpreter->environment, expr->as.assign.name.start, value);
    return value;
}

static Value evaluate_call(Interpreter* interpreter, Expr* expr) {
    if (expr->as.call.callee->type == EXPR_VARIABLE) {
        const char* name = expr->as.call.callee->as.variable.name.start;
        if (strcmp(name, "update_label") == 0) {
            if (expr->as.call.arg_count == 1) {
                Value arg = evaluate_expr(interpreter, expr->as.call.arguments[0]);
                if (arg.type == VAL_STRING) {
                    gtk_label_set_text(GTK_LABEL(label), arg.as.string);
                    gtk_widget_queue_draw(label);
                    if (window) {
                        gtk_widget_queue_draw(window);
                        gtk_window_present(GTK_WINDOW(window));
                    }
                }
            }
            return make_nil();
        }
        Function* func = find_function(interpreter, name);
        if (func) {
            // create new env
            Environment* old_env = interpreter->environment;
            Environment new_env;
            init_environment(&new_env);
            interpreter->environment = &new_env;
            // set params
            for (int i = 0; i < func->param_count; i++) {
                Value arg = evaluate_expr(interpreter, expr->as.call.arguments[i]);
                char* param_name = malloc(func->params[i].length + 1);
                memcpy(param_name, func->params[i].start, func->params[i].length);
                param_name[func->params[i].length] = '\0';
                set_environment(&new_env, param_name, arg);
            }
            // execute body
            execute_stmt(interpreter, func->body);
            // restore env
            interpreter->environment = old_env;
            return make_nil(); // no return
        }
    }
    return make_nil();
}

static Value evaluate_expr(Interpreter* interpreter, Expr* expr) {
    switch (expr->type) {
        case EXPR_BINARY: return evaluate_binary(interpreter, expr);
        case EXPR_UNARY: return evaluate_unary(interpreter, expr);
        case EXPR_LITERAL: return evaluate_literal(interpreter, expr);
        case EXPR_VARIABLE: return evaluate_variable(interpreter, expr);
        case EXPR_ASSIGN: return evaluate_assign(interpreter, expr);
        case EXPR_CALL: return evaluate_call(interpreter, expr);
    }
    return make_nil();
}

static void execute_expression(Interpreter* interpreter, Stmt* stmt) {
    evaluate_expr(interpreter, stmt->as.expression.expression);
}

static void execute_print(Interpreter* interpreter, Stmt* stmt) {
    Value value = evaluate_expr(interpreter, stmt->as.print.expression);
    switch (value.type) {
        case VAL_NIL: printf("nil\n"); break;
        case VAL_BOOL: printf("%s\n", value.as.boolean ? "true" : "false"); break;
        case VAL_NUMBER: printf("%g\n", value.as.number); break;
        case VAL_STRING: printf("%s\n", value.as.string); break;
    }
}

static void execute_var_decl(Interpreter* interpreter, Stmt* stmt) {
    Value value = make_nil();
    if (stmt->as.var_decl.initializer) {
        value = evaluate_expr(interpreter, stmt->as.var_decl.initializer);
    }
    set_environment(interpreter->environment, stmt->as.var_decl.name.start, value);
}

static void execute_block(Interpreter* interpreter, Stmt* stmt) {
    for (int i = 0; i < stmt->as.block.count; i++) {
        execute_stmt(interpreter, stmt->as.block.statements[i]);
    }
}

static void execute_if(Interpreter* interpreter, Stmt* stmt) {
    if (is_truthy(evaluate_expr(interpreter, stmt->as.if_stmt.condition))) {
        execute_stmt(interpreter, stmt->as.if_stmt.then_branch);
    } else if (stmt->as.if_stmt.else_branch) {
        execute_stmt(interpreter, stmt->as.if_stmt.else_branch);
    }
}

static void execute_while(Interpreter* interpreter, Stmt* stmt) {
    while (is_truthy(evaluate_expr(interpreter, stmt->as.while_stmt.condition))) {
        execute_stmt(interpreter, stmt->as.while_stmt.body);
    }
}



static void on_button_clicked(GtkWidget* widget, gpointer data) {
    Interpreter* interpreter = (Interpreter*)data;
    if (interpreter->on_click_func_name) {
        printf("Calling function: %s\n", interpreter->on_click_func_name);
        Function* func = find_function(interpreter, interpreter->on_click_func_name);
        if (func) {
            printf("Function found, executing\n");
            // create new env
            Environment* old_env = interpreter->environment;
            Environment new_env;
            init_environment(&new_env);
            interpreter->environment = &new_env;
            // no params for now
            execute_stmt(interpreter, func->body);
            interpreter->environment = old_env;
            return;
        } else {
            printf("Function not found\n");
        }
    }
    printf("No on_click or function not found, setting default\n");
    gtk_label_set_text(GTK_LABEL(label), "Button clicked!");
}

static void execute_gui_window(Interpreter* interpreter, Stmt* stmt) {
    (void)interpreter;
    if (window) {
        gtk_widget_destroy(window);
    }
    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), g_strndup(stmt->as.gui_window.title.start + 1, stmt->as.gui_window.title.length - 2));
    gtk_window_set_default_size(GTK_WINDOW(window), 400, 300);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(window), vbox);
    gtk_widget_show_all(window);
}

static void execute_gui_button(Interpreter* interpreter, Stmt* stmt) {
    if (!window) return;
    if (button) {
        gtk_widget_destroy(button);
    }
    button = gtk_button_new_with_label(g_strndup(stmt->as.gui_button.text.start + 1, stmt->as.gui_button.text.length - 2));
    if (stmt->as.gui_button.on_click.type != TOKEN_EOF) {
        interpreter->on_click_func_name = malloc(stmt->as.gui_button.on_click.length + 1);
        memcpy(interpreter->on_click_func_name, stmt->as.gui_button.on_click.start, stmt->as.gui_button.on_click.length);
        interpreter->on_click_func_name[stmt->as.gui_button.on_click.length] = '\0';
    }
    g_signal_connect(button, "clicked", G_CALLBACK(on_button_clicked), interpreter);
    GtkWidget* container = gtk_bin_get_child(GTK_BIN(window));
    gtk_box_pack_start(GTK_BOX(container), button, FALSE, FALSE, 0);
    gtk_widget_show(button);
}

static void execute_gui_label(Interpreter* interpreter, Stmt* stmt) {
    (void)interpreter;
    if (!window) return;
    if (label) {
        gtk_widget_destroy(label);
    }
    label = gtk_label_new(g_strndup(stmt->as.gui_label.text.start + 1, stmt->as.gui_label.text.length - 2));
    GtkWidget* container = gtk_bin_get_child(GTK_BIN(window));
    gtk_box_pack_start(GTK_BOX(container), label, FALSE, FALSE, 0);
    gtk_widget_show(label);
}

static void execute_help(Interpreter* interpreter, Stmt* stmt) {
    (void)interpreter;
    (void)stmt;
    printf("Welcome to .ORG Programming Language Help!\n\n");
    printf("Syntax:\n");
    printf("var name = value;          // declare variable\n");
    printf("print expression;          // print value\n");
    printf("if (condition) { statements } [else { statements }]\n");
    printf("while (condition) { statements }\n");
    printf("fun name(params) { statements }  // define function\n");
    printf("name(args);                // call function\n");
    printf("update_label(\"text\");      // update GUI label\n");
    printf("window \"title\";           // create GUI window\n");
    printf("button \"text\" on_click func; // add button with click handler\n");
    printf("label \"text\";             // add label\n");
    printf("start_timer func interval; // start timer to call func every interval ms\n");
    printf("help;                      // show this help\n\n");
    printf("Data types: numbers, strings, booleans, nil\n");
    printf("Operators: +, -, *, /, ==, !=, <, >, <=, >=\n");
    printf("Logical: and, or, !\n");
    printf("Assignment: name = value;\n");
}

static gboolean timer_callback(gpointer data) {
    Interpreter* interpreter = (Interpreter*)data;
    if (interpreter->timer_func_name) {
        Function* func = find_function(interpreter, interpreter->timer_func_name);
        if (func) {
            // execute in current env (global)
            execute_stmt(interpreter, func->body);
        }
    }
    return TRUE; // continue
}

static void execute_start_timer(Interpreter* interpreter, Stmt* stmt) {
    interpreter->timer_func_name = malloc(stmt->as.start_timer.func_name.length + 1);
    memcpy(interpreter->timer_func_name, stmt->as.start_timer.func_name.start, stmt->as.start_timer.func_name.length);
    interpreter->timer_func_name[stmt->as.start_timer.func_name.length] = '\0';
    interpreter->timer_interval = atoi(stmt->as.start_timer.duration.start);
    g_timeout_add(interpreter->timer_interval, timer_callback, interpreter);
}

static void execute_stmt(Interpreter* interpreter, Stmt* stmt) {
    switch (stmt->type) {
        case STMT_EXPRESSION: execute_expression(interpreter, stmt); break;
        case STMT_PRINT: execute_print(interpreter, stmt); break;
        case STMT_VAR_DECL: execute_var_decl(interpreter, stmt); break;
        case STMT_BLOCK: execute_block(interpreter, stmt); break;
        case STMT_IF: execute_if(interpreter, stmt); break;
        case STMT_WHILE: execute_while(interpreter, stmt); break;
        case STMT_FUNCTION: {
            interpreter->function_count++;
            interpreter->functions = realloc(interpreter->functions, sizeof(Function) * interpreter->function_count);
            Function* func = &interpreter->functions[interpreter->function_count - 1];
            func->name = malloc(stmt->as.function.name.length + 1);
            memcpy(func->name, stmt->as.function.name.start, stmt->as.function.name.length);
            func->name[stmt->as.function.name.length] = '\0';
            func->params = stmt->as.function.params;
            func->param_count = stmt->as.function.param_count;
            func->body = stmt->as.function.body;
            break;
        }
        case STMT_RETURN: break; // no return handling
        case STMT_GUI_WINDOW: execute_gui_window(interpreter, stmt); break;
        case STMT_GUI_BUTTON: execute_gui_button(interpreter, stmt); break;
        case STMT_GUI_LABEL: execute_gui_label(interpreter, stmt); break;
        case STMT_START_TIMER: execute_start_timer(interpreter, stmt); break;
        case STMT_HELP: execute_help(interpreter, stmt); break;
        // skip others
    }
}

void interpret(Interpreter* interpreter, Stmt** statements, int count) {
    for (int i = 0; i < count; i++) {
        execute_stmt(interpreter, statements[i]);
    }
}
