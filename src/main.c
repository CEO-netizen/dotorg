#include <stdio.h>
#include <stdlib.h>
#include <gtk/gtk.h>
#include "lexer.h"
#include "parser.h"
#include "interpreter.h"

static char* read_file(const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file) {
        fprintf(stderr, "Could not open file \"%s\".\n", path);
        exit(74);
    }
    fseek(file, 0L, SEEK_END);
    size_t file_size = ftell(file);
    rewind(file);
    char* buffer = (char*)malloc(file_size + 1);
    if (!buffer) {
        fprintf(stderr, "Not enough memory to read \"%s\".\n", path);
        exit(74);
    }
    size_t bytes_read = fread(buffer, sizeof(char), file_size, file);
    if (bytes_read < file_size) {
        fprintf(stderr, "Could not read file \"%s\".\n", path);
        exit(74);
    }
    buffer[bytes_read] = '\0';
    fclose(file);
    return buffer;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: org <file.org>\n");
        exit(64);
    }
    gtk_init(&argc, &argv);
    char* source = read_file(argv[1]);
    Lexer lexer;
    init_lexer(&lexer, source);
    // collect tokens
    Token* tokens = NULL;
    int token_count = 0;
    Token token;
    do {
        token = next_token(&lexer);
        token_count++;
        tokens = realloc(tokens, sizeof(Token) * token_count);
        tokens[token_count - 1] = token;
    } while (token.type != TOKEN_EOF);
    Parser parser;
    init_parser(&parser, tokens, token_count);
    int stmt_count;
    Stmt** statements = parse(&parser, &stmt_count);
    Interpreter interpreter;
    init_interpreter(&interpreter);
    interpret(&interpreter, statements, stmt_count);
    free(source);
    gtk_main();
    return 0;
}
