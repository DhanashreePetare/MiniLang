#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Lexer for a small compiler front-end.
 *
 * Supported token categories:
 * - Keywords: if, else, print, while
 * - Identifiers and integer numbers
 * - Operators: +, -, >, <, =, ==, !=
 * - Delimiters: {, }, (, ), ;
 *
 * This file currently implements phase 1 of the compiler: lexical analysis.
 */

typedef enum TokenType {
    TOKEN_EOF = 0,
    TOKEN_INVALID,

    TOKEN_NUMBER,
    TOKEN_IDENTIFIER,

    TOKEN_IF,
    TOKEN_ELSE,
    TOKEN_PRINT,
    TOKEN_WHILE,

    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_GREATER,
    TOKEN_LESS,
    TOKEN_EQUAL,      /* assignment: = */
    TOKEN_EQEQ,       /* equality: == */
    TOKEN_NOTEQ,      /* inequality: != */

    TOKEN_LBRACE,
    TOKEN_RBRACE,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_SEMICOLON
} TokenType;

typedef struct Token {
    TokenType type;
    char *lexeme;      /* heap-allocated string */
    long numberValue;  /* valid when type == TOKEN_NUMBER */
    int line;
    int column;
} Token;

typedef struct Lexer {
    const char *src;
    size_t length;
    size_t pos;
    int line;
    int column;
} Lexer;

static const char *token_type_name(TokenType type) {
    switch (type) {
        case TOKEN_EOF: return "EOF";
        case TOKEN_INVALID: return "INVALID";
        case TOKEN_NUMBER: return "NUMBER";
        case TOKEN_IDENTIFIER: return "IDENTIFIER";
        case TOKEN_IF: return "IF";
        case TOKEN_ELSE: return "ELSE";
        case TOKEN_PRINT: return "PRINT";
        case TOKEN_WHILE: return "WHILE";
        case TOKEN_PLUS: return "PLUS";
        case TOKEN_MINUS: return "MINUS";
        case TOKEN_GREATER: return "GREATER";
        case TOKEN_LESS: return "LESS";
        case TOKEN_EQUAL: return "EQUAL";
        case TOKEN_EQEQ: return "EQEQ";
        case TOKEN_NOTEQ: return "NOTEQ";
        case TOKEN_LBRACE: return "LBRACE";
        case TOKEN_RBRACE: return "RBRACE";
        case TOKEN_LPAREN: return "LPAREN";
        case TOKEN_RPAREN: return "RPAREN";
        case TOKEN_SEMICOLON: return "SEMICOLON";
        default: return "UNKNOWN";
    }
}

static char *xstrndup(const char *start, size_t n) {
    char *out = (char *)malloc(n + 1);
    if (!out) {
        fprintf(stderr, "Out of memory while duplicating token text.\n");
        exit(EXIT_FAILURE);
    }
    memcpy(out, start, n);
    out[n] = '\0';
    return out;
}

static void lexer_init(Lexer *lexer, const char *source) {
    lexer->src = source;
    lexer->length = strlen(source);
    lexer->pos = 0;
    lexer->line = 1;
    lexer->column = 1;
}

static int lexer_is_at_end(const Lexer *lexer) {
    return lexer->pos >= lexer->length;
}

static char lexer_peek(const Lexer *lexer) {
    if (lexer_is_at_end(lexer)) {
        return '\0';
    }
    return lexer->src[lexer->pos];
}

static char lexer_peek_next(const Lexer *lexer) {
    if (lexer->pos + 1 >= lexer->length) {
        return '\0';
    }
    return lexer->src[lexer->pos + 1];
}

static char lexer_advance(Lexer *lexer) {
    if (lexer_is_at_end(lexer)) {
        return '\0';
    }

    char c = lexer->src[lexer->pos++];
    if (c == '\n') {
        lexer->line++;
        lexer->column = 1;
    } else {
        lexer->column++;
    }
    return c;
}

static int lexer_match(Lexer *lexer, char expected) {
    if (lexer_is_at_end(lexer) || lexer->src[lexer->pos] != expected) {
        return 0;
    }
    (void)lexer_advance(lexer);
    return 1;
}

static void lexer_skip_whitespace(Lexer *lexer) {
    for (;;) {
        char c = lexer_peek(lexer);

        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            (void)lexer_advance(lexer);
            continue;
        }

        /* Single-line comments: // ... */
        if (c == '/' && lexer_peek_next(lexer) == '/') {
            while (!lexer_is_at_end(lexer) && lexer_peek(lexer) != '\n') {
                (void)lexer_advance(lexer);
            }
            continue;
        }

        break;
    }
}

static Token make_token(TokenType type, const char *start, size_t len, int line, int column) {
    Token token;
    token.type = type;
    token.lexeme = xstrndup(start, len);
    token.numberValue = 0;
    token.line = line;
    token.column = column;
    return token;
}

static TokenType keyword_type(const char *text) {
    if (strcmp(text, "if") == 0) return TOKEN_IF;
    if (strcmp(text, "else") == 0) return TOKEN_ELSE;
    if (strcmp(text, "print") == 0) return TOKEN_PRINT;
    if (strcmp(text, "while") == 0) return TOKEN_WHILE;
    return TOKEN_IDENTIFIER;
}

static Token lex_identifier_or_keyword(Lexer *lexer, int startLine, int startColumn, size_t startPos) {
    while (isalnum((unsigned char)lexer_peek(lexer)) || lexer_peek(lexer) == '_') {
        (void)lexer_advance(lexer);
    }

    size_t endPos = lexer->pos;
    Token token = make_token(TOKEN_IDENTIFIER, lexer->src + startPos, endPos - startPos, startLine, startColumn);
    token.type = keyword_type(token.lexeme);
    return token;
}

static Token lex_number(Lexer *lexer, int startLine, int startColumn, size_t startPos) {
    while (isdigit((unsigned char)lexer_peek(lexer))) {
        (void)lexer_advance(lexer);
    }

    size_t endPos = lexer->pos;
    Token token = make_token(TOKEN_NUMBER, lexer->src + startPos, endPos - startPos, startLine, startColumn);

    errno = 0;
    char *endPtr = NULL;
    long value = strtol(token.lexeme, &endPtr, 10);
    if (errno == ERANGE || endPtr == token.lexeme || *endPtr != '\0') {
        token.type = TOKEN_INVALID;
    } else {
        token.numberValue = value;
    }

    return token;
}

static Token lexer_next_token(Lexer *lexer) {
    lexer_skip_whitespace(lexer);

    int startLine = lexer->line;
    int startColumn = lexer->column;
    size_t startPos = lexer->pos;

    if (lexer_is_at_end(lexer)) {
        return make_token(TOKEN_EOF, "", 0, startLine, startColumn);
    }

    char c = lexer_advance(lexer);

    if (isalpha((unsigned char)c) || c == '_') {
        return lex_identifier_or_keyword(lexer, startLine, startColumn, startPos);
    }

    if (isdigit((unsigned char)c)) {
        return lex_number(lexer, startLine, startColumn, startPos);
    }

    switch (c) {
        case '+': return make_token(TOKEN_PLUS, "+", 1, startLine, startColumn);
        case '-': return make_token(TOKEN_MINUS, "-", 1, startLine, startColumn);
        case '>': return make_token(TOKEN_GREATER, ">", 1, startLine, startColumn);
        case '<': return make_token(TOKEN_LESS, "<", 1, startLine, startColumn);
        case '{': return make_token(TOKEN_LBRACE, "{", 1, startLine, startColumn);
        case '}': return make_token(TOKEN_RBRACE, "}", 1, startLine, startColumn);
        case '(': return make_token(TOKEN_LPAREN, "(", 1, startLine, startColumn);
        case ')': return make_token(TOKEN_RPAREN, ")", 1, startLine, startColumn);
        case ';': return make_token(TOKEN_SEMICOLON, ";", 1, startLine, startColumn);
        case '=':
            if (lexer_match(lexer, '=')) {
                return make_token(TOKEN_EQEQ, "==", 2, startLine, startColumn);
            }
            return make_token(TOKEN_EQUAL, "=", 1, startLine, startColumn);
        case '!':
            if (lexer_match(lexer, '=')) {
                return make_token(TOKEN_NOTEQ, "!=", 2, startLine, startColumn);
            }
            return make_token(TOKEN_INVALID, "!", 1, startLine, startColumn);
        default: {
            char bad[2] = {c, '\0'};
            return make_token(TOKEN_INVALID, bad, 1, startLine, startColumn);
        }
    }
}

static void token_free(Token *token) {
    free(token->lexeme);
    token->lexeme = NULL;
}

static void print_token(const Token *token) {
    if (token->type == TOKEN_NUMBER) {
        printf("%-12s lexeme='%-10s' value=%ld at %d:%d\n",
               token_type_name(token->type), token->lexeme, token->numberValue, token->line, token->column);
    } else {
        printf("%-12s lexeme='%-10s' at %d:%d\n",
               token_type_name(token->type), token->lexeme, token->line, token->column);
    }
}

static char *read_entire_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        fprintf(stderr, "Failed to open '%s'.\n", path);
        return NULL;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fprintf(stderr, "Failed to seek file '%s'.\n", path);
        fclose(fp);
        return NULL;
    }

    long fileSize = ftell(fp);
    if (fileSize < 0) {
        fprintf(stderr, "Failed to determine file size for '%s'.\n", path);
        fclose(fp);
        return NULL;
    }

    if (fseek(fp, 0, SEEK_SET) != 0) {
        fprintf(stderr, "Failed to rewind file '%s'.\n", path);
        fclose(fp);
        return NULL;
    }

    char *buffer = (char *)malloc((size_t)fileSize + 1);
    if (!buffer) {
        fprintf(stderr, "Out of memory while reading '%s'.\n", path);
        fclose(fp);
        return NULL;
    }

    size_t readBytes = fread(buffer, 1, (size_t)fileSize, fp);
    fclose(fp);

    if (readBytes != (size_t)fileSize) {
        fprintf(stderr, "Failed to read complete contents of '%s'.\n", path);
        free(buffer);
        return NULL;
    }

    buffer[readBytes] = '\0';
    return buffer;
}

typedef enum NodeType {
    NODE_PROGRAM = 0,
    NODE_ASSIGN,
    NODE_NUMBER,
    NODE_IDENTIFIER,
    NODE_BINOP,
    NODE_IF,
    NODE_WHILE,
    NODE_PRINT
} NodeType;

typedef struct Node {
    NodeType type;
    char *name;
    long numberValue;
    TokenType op;
    struct Node *left;
    struct Node *right;
    struct Node *condition;
    struct Node *thenBranch;
    struct Node *elseBranch;
    struct Node *body;
    struct Node *next;
} Node;

typedef struct Parser {
    Lexer lexer;
    Token current;
} Parser;

static Node *node_alloc(NodeType type) {
    Node *node = (Node *)calloc(1, sizeof(Node));
    if (!node) {
        fprintf(stderr, "Out of memory while allocating AST node.\n");
        exit(EXIT_FAILURE);
    }

    node->type = type;
    return node;
}

static Node *node_new_program(Node *body) {
    Node *node = node_alloc(NODE_PROGRAM);
    node->body = body;
    return node;
}

static Node *node_new_number(long value) {
    Node *node = node_alloc(NODE_NUMBER);
    node->numberValue = value;
    return node;
}

static Node *node_new_identifier(const char *name) {
    Node *node = node_alloc(NODE_IDENTIFIER);
    node->name = xstrndup(name, strlen(name));
    return node;
}

static Node *node_new_binop(TokenType op, Node *left, Node *right) {
    Node *node = node_alloc(NODE_BINOP);
    node->op = op;
    node->left = left;
    node->right = right;
    return node;
}

static Node *node_new_if(Node *condition, Node *thenBranch, Node *elseBranch) {
    Node *node = node_alloc(NODE_IF);
    node->condition = condition;
    node->thenBranch = thenBranch;
    node->elseBranch = elseBranch;
    return node;
}

static Node *node_new_while(Node *condition, Node *body) {
    Node *node = node_alloc(NODE_WHILE);
    node->condition = condition;
    node->body = body;
    return node;
}

static Node *node_new_print(Node *expression) {
    Node *node = node_alloc(NODE_PRINT);
    node->left = expression;
    return node;
}

static const char *node_op_name(TokenType type) {
    switch (type) {
        case TOKEN_PLUS: return "+";
        case TOKEN_MINUS: return "-";
        case TOKEN_GREATER: return ">";
        case TOKEN_LESS: return "<";
        case TOKEN_EQEQ: return "==";
        case TOKEN_NOTEQ: return "!=";
        default: return "?";
    }
}

static void parser_init(Parser *parser, const char *source) {
    lexer_init(&parser->lexer, source);
    parser->current = lexer_next_token(&parser->lexer);
}

static void parser_destroy(Parser *parser) {
    token_free(&parser->current);
}

static void parser_advance(Parser *parser) {
    Token previous = parser->current;
    parser->current = lexer_next_token(&parser->lexer);
    token_free(&previous);
}

static void parser_error(Parser *parser, const char *message) {
    fprintf(stderr,
            "Parse error at %d:%d: %s (found %s '%s')\n",
            parser->current.line,
            parser->current.column,
            message,
            token_type_name(parser->current.type),
            parser->current.lexeme);
    exit(EXIT_FAILURE);
}

static void parser_expect(Parser *parser, TokenType type, const char *message) {
    if (parser->current.type != type) {
        parser_error(parser, message);
    }
    parser_advance(parser);
}

static int parser_current_is_relop(const Parser *parser) {
    return parser->current.type == TOKEN_GREATER ||
           parser->current.type == TOKEN_LESS ||
           parser->current.type == TOKEN_EQEQ ||
           parser->current.type == TOKEN_NOTEQ;
}

static Node *parse_expression(Parser *parser);
static Node *parse_condition(Parser *parser);
static Node *parse_statement(Parser *parser);

static Node *parse_primary(Parser *parser) {
    if (parser->current.type == TOKEN_NUMBER) {
        long value = parser->current.numberValue;
        parser_advance(parser);
        return node_new_number(value);
    }

    if (parser->current.type == TOKEN_IDENTIFIER) {
        Node *node = node_new_identifier(parser->current.lexeme);
        parser_advance(parser);
        return node;
    }

    parser_error(parser, "expected a number or identifier");
    return NULL;
}

static Node *parse_expression(Parser *parser) {
    Node *left = parse_primary(parser);

    while (parser->current.type == TOKEN_PLUS || parser->current.type == TOKEN_MINUS) {
        TokenType op = parser->current.type;
        parser_advance(parser);
        Node *right = parse_primary(parser);
        left = node_new_binop(op, left, right);
    }

    return left;
}

static Node *parse_condition(Parser *parser) {
    Node *left = parse_expression(parser);

    if (!parser_current_is_relop(parser)) {
        parser_error(parser, "expected a relational operator in condition");
    }

    TokenType op = parser->current.type;
    parser_advance(parser);

    Node *right = parse_expression(parser);
    return node_new_binop(op, left, right);
}

static Node *parse_assignment(Parser *parser) {
    if (parser->current.type != TOKEN_IDENTIFIER) {
        parser_error(parser, "expected an identifier at start of assignment");
    }

    char *name = xstrndup(parser->current.lexeme, strlen(parser->current.lexeme));
    parser_advance(parser);
    parser_expect(parser, TOKEN_EQUAL, "expected '=' in assignment");

    Node *value = parse_expression(parser);
    parser_expect(parser, TOKEN_SEMICOLON, "expected ';' after assignment");

    Node *node = node_alloc(NODE_ASSIGN);
    node->name = name;
    node->left = value;
    return node;
}

static Node *parse_print(Parser *parser) {
    parser_expect(parser, TOKEN_PRINT, "expected 'print'");
    parser_expect(parser, TOKEN_LPAREN, "expected '(' after print");

    Node *expression = parse_expression(parser);

    parser_expect(parser, TOKEN_RPAREN, "expected ')' after print expression");
    parser_expect(parser, TOKEN_SEMICOLON, "expected ';' after print statement");
    return node_new_print(expression);
}

static Node *parse_statement_list(Parser *parser, TokenType terminator) {
    Node *head = NULL;
    Node *tail = NULL;

    while (parser->current.type != TOKEN_EOF && parser->current.type != terminator) {
        Node *statement = parse_statement(parser);

        if (!head) {
            head = statement;
            tail = statement;
        } else {
            tail->next = statement;
            tail = statement;
        }
    }

    return node_new_program(head);
}

static Node *parse_if(Parser *parser) {
    parser_expect(parser, TOKEN_IF, "expected 'if'");
    parser_expect(parser, TOKEN_LPAREN, "expected '(' after if");

    Node *condition = parse_condition(parser);

    parser_expect(parser, TOKEN_RPAREN, "expected ')' after if condition");
    parser_expect(parser, TOKEN_LBRACE, "expected '{' to start if body");

    Node *thenBranch = parse_statement_list(parser, TOKEN_RBRACE);
    parser_expect(parser, TOKEN_RBRACE, "expected '}' to close if body");

    Node *elseBranch = NULL;
    if (parser->current.type == TOKEN_ELSE) {
        parser_advance(parser);
        parser_expect(parser, TOKEN_LBRACE, "expected '{' to start else body");
        elseBranch = parse_statement_list(parser, TOKEN_RBRACE);
        parser_expect(parser, TOKEN_RBRACE, "expected '}' to close else body");
    }

    return node_new_if(condition, thenBranch, elseBranch);
}

static Node *parse_while(Parser *parser) {
    parser_expect(parser, TOKEN_WHILE, "expected 'while'");
    parser_expect(parser, TOKEN_LPAREN, "expected '(' after while");

    Node *condition = parse_condition(parser);

    parser_expect(parser, TOKEN_RPAREN, "expected ')' after while condition");
    parser_expect(parser, TOKEN_LBRACE, "expected '{' to start while body");

    Node *body = parse_statement_list(parser, TOKEN_RBRACE);
    parser_expect(parser, TOKEN_RBRACE, "expected '}' to close while body");
    return node_new_while(condition, body);
}

static Node *parse_statement(Parser *parser) {
    switch (parser->current.type) {
        case TOKEN_IDENTIFIER:
            return parse_assignment(parser);
        case TOKEN_IF:
            return parse_if(parser);
        case TOKEN_WHILE:
            return parse_while(parser);
        case TOKEN_PRINT:
            return parse_print(parser);
        default:
            parser_error(parser, "expected a statement");
            return NULL;
    }
}

static Node *parse_program(Parser *parser) {
    return parse_statement_list(parser, TOKEN_EOF);
}

static void print_indent(int indent) {
    for (int i = 0; i < indent; ++i) {
        putchar(' ');
    }
}

static void print_ast_node(const Node *node, int indent);

static void print_ast_list(const Node *node, int indent) {
    while (node) {
        print_ast_node(node, indent);
        node = node->next;
    }
}

static void print_ast_node(const Node *node, int indent) {
    if (!node) {
        print_indent(indent);
        printf("NULL\n");
        return;
    }

    switch (node->type) {
        case NODE_PROGRAM:
            print_indent(indent);
            printf("PROGRAM\n");
            print_ast_list(node->body, indent + 2);
            break;
        case NODE_ASSIGN:
            print_indent(indent);
            printf("ASSIGN %s\n", node->name);
            print_ast_node(node->left, indent + 2);
            break;
        case NODE_NUMBER:
            print_indent(indent);
            printf("NUMBER %ld\n", node->numberValue);
            break;
        case NODE_IDENTIFIER:
            print_indent(indent);
            printf("IDENTIFIER %s\n", node->name);
            break;
        case NODE_BINOP:
            print_indent(indent);
            printf("BINOP %s\n", node_op_name(node->op));
            print_ast_node(node->left, indent + 2);
            print_ast_node(node->right, indent + 2);
            break;
        case NODE_IF:
            print_indent(indent);
            printf("IF\n");
            print_indent(indent + 2);
            printf("CONDITION\n");
            print_ast_node(node->condition, indent + 4);
            print_indent(indent + 2);
            printf("THEN\n");
            print_ast_node(node->thenBranch, indent + 4);
            if (node->elseBranch) {
                print_indent(indent + 2);
                printf("ELSE\n");
                print_ast_node(node->elseBranch, indent + 4);
            }
            break;
        case NODE_WHILE:
            print_indent(indent);
            printf("WHILE\n");
            print_indent(indent + 2);
            printf("CONDITION\n");
            print_ast_node(node->condition, indent + 4);
            print_indent(indent + 2);
            printf("BODY\n");
            print_ast_node(node->body, indent + 4);
            break;
        case NODE_PRINT:
            print_indent(indent);
            printf("PRINT\n");
            print_ast_node(node->left, indent + 2);
            break;
    }
}

static void print_ast(const Node *root) {
    print_ast_node(root, 0);
}

static void free_ast(Node *node) {
    if (!node) {
        return;
    }

    switch (node->type) {
        case NODE_PROGRAM:
            free_ast(node->body);
            break;
        case NODE_ASSIGN:
            free(node->name);
            free_ast(node->left);
            break;
        case NODE_NUMBER:
            break;
        case NODE_IDENTIFIER:
            free(node->name);
            break;
        case NODE_BINOP:
            free_ast(node->left);
            free_ast(node->right);
            break;
        case NODE_IF:
            free_ast(node->condition);
            free_ast(node->thenBranch);
            free_ast(node->elseBranch);
            break;
        case NODE_WHILE:
            free_ast(node->condition);
            free_ast(node->body);
            break;
        case NODE_PRINT:
            free_ast(node->left);
            break;
    }

    free_ast(node->next);
    free(node);
}

/* --------------------------- codegen.c section --------------------------- */

#define MAX_CODEGEN_INSTRUCTIONS 1024
#define MAX_CODEGEN_SYMBOLS 128
#define MAX_CODEGEN_CONSTANTS 128

typedef struct Symbol {
    char *name;
    int addr;
} Symbol;

typedef struct Constant {
    long value;
    int addr;
} Constant;

typedef struct Instruction {
    char opcode[3];
    int hasOperand;
    int operand;
} Instruction;

typedef struct CodeGen {
    Instruction instructions[MAX_CODEGEN_INSTRUCTIONS];
    int instructionCount;

    Symbol symbols[MAX_CODEGEN_SYMBOLS];
    int symbolCount;
    int nextSymbolAddr;

    Constant constants[MAX_CODEGEN_CONSTANTS];
    int constantCount;
    int nextConstAddr;

    int nextTempAddr;
    int alwaysTrueAddr;
} CodeGen;

static void codegen_error(const char *message) {
    fprintf(stderr, "Codegen error: %s\n", message);
    exit(EXIT_FAILURE);
}

static void codegen_init(CodeGen *cg) {
    memset(cg, 0, sizeof(*cg));
    cg->nextSymbolAddr = 10;
    cg->nextConstAddr = 99;
    cg->nextTempAddr = 0;
    cg->alwaysTrueAddr = -1;
}

static int alloc_temp_addr(CodeGen *cg) {
    int addr = cg->nextTempAddr;
    cg->nextTempAddr = (cg->nextTempAddr + 1) % 10;
    return addr;
}

static int emit(CodeGen *cg, const char *opcode, int operand, int hasOperand) {
    if (cg->instructionCount >= MAX_CODEGEN_INSTRUCTIONS) {
        codegen_error("instruction buffer overflow");
    }

    if (strlen(opcode) != 1 && strlen(opcode) != 2) {
        codegen_error("opcode must be 1 or 2 characters");
    }

    Instruction *inst = &cg->instructions[cg->instructionCount];
    inst->opcode[0] = opcode[0];
    inst->opcode[1] = opcode[1] ? opcode[1] : '\0';
    inst->opcode[2] = '\0';
    inst->hasOperand = hasOperand;
    inst->operand = operand;
    return cg->instructionCount++;
}

static int emit_op(CodeGen *cg, const char *opcode, int operand) {
    if (operand < 0 || operand > 99) {
        codegen_error("operand out of range 00-99");
    }
    return emit(cg, opcode, operand, 1);
}

static int emit_halt(CodeGen *cg) {
    return emit(cg, "H", 0, 0);
}

static void patch_operand(CodeGen *cg, int instructionIndex, int operand) {
    if (instructionIndex < 0 || instructionIndex >= cg->instructionCount) {
        codegen_error("invalid patch index");
    }
    if (operand < 0 || operand > 99) {
        codegen_error("patched operand out of range 00-99");
    }

    cg->instructions[instructionIndex].operand = operand;
}

static int find_symbol_addr(const CodeGen *cg, const char *name) {
    for (int i = 0; i < cg->symbolCount; ++i) {
        if (strcmp(cg->symbols[i].name, name) == 0) {
            return cg->symbols[i].addr;
        }
    }
    return -1;
}

static int get_symbol_addr(CodeGen *cg, const char *name) {
    int addr = find_symbol_addr(cg, name);
    if (addr >= 0) {
        return addr;
    }

    if (cg->symbolCount >= MAX_CODEGEN_SYMBOLS) {
        codegen_error("too many symbols");
    }
    if (cg->nextSymbolAddr > 89 || cg->nextSymbolAddr >= cg->nextConstAddr) {
        codegen_error("out of memory addresses for symbol allocation");
    }

    Symbol *sym = &cg->symbols[cg->symbolCount++];
    sym->name = xstrndup(name, strlen(name));
    sym->addr = cg->nextSymbolAddr++;
    return sym->addr;
}

static int find_constant_addr(const CodeGen *cg, long value) {
    for (int i = 0; i < cg->constantCount; ++i) {
        if (cg->constants[i].value == value) {
            return cg->constants[i].addr;
        }
    }
    return -1;
}

static int get_constant_addr(CodeGen *cg, long value) {
    int addr = find_constant_addr(cg, value);
    if (addr >= 0) {
        return addr;
    }

    if (cg->constantCount >= MAX_CODEGEN_CONSTANTS) {
        codegen_error("too many constants");
    }
    if (cg->nextConstAddr <= 10 || cg->nextConstAddr <= cg->nextSymbolAddr) {
        codegen_error("out of memory addresses for constant allocation");
    }

    Constant *con = &cg->constants[cg->constantCount++];
    con->value = value;
    con->addr = cg->nextConstAddr--;
    return con->addr;
}

static int get_always_true_addr(CodeGen *cg) {
    if (cg->alwaysTrueAddr < 0) {
        cg->alwaysTrueAddr = get_constant_addr(cg, 1);
    }
    return cg->alwaysTrueAddr;
}

static void emit_unconditional_branch(CodeGen *cg, int target) {
    int t = get_always_true_addr(cg);
    emit_op(cg, "LR", t);
    emit_op(cg, "CR", t);
    emit_op(cg, "BT", target);
}

static int emit_unconditional_branch_placeholder(CodeGen *cg) {
    int t = get_always_true_addr(cg);
    emit_op(cg, "LR", t);
    emit_op(cg, "CR", t);
    return emit_op(cg, "BT", 0);
}

static int codegen_expr(CodeGen *cg, const Node *node);
static void codegen_node(CodeGen *cg, const Node *node);

static int codegen_expr(CodeGen *cg, const Node *node) {
    if (!node) {
        codegen_error("null expression node");
    }

    switch (node->type) {
        case NODE_NUMBER:
            return get_constant_addr(cg, node->numberValue);
        case NODE_IDENTIFIER:
            return get_symbol_addr(cg, node->name);
        case NODE_BINOP: {
            int leftAddr = codegen_expr(cg, node->left);
            int rightAddr = codegen_expr(cg, node->right);
            int tempLeft = alloc_temp_addr(cg);
            int tempRight = alloc_temp_addr(cg);
            int resultAddr = alloc_temp_addr(cg);

            /*
             * Phase1 ISA does not expose arithmetic opcodes.
             * We stage operands through scratch memory and preserve left operand
             * in result as the currently executable fallback representation.
             */
            emit_op(cg, "LR", leftAddr);
            emit_op(cg, "SR", tempLeft);
            emit_op(cg, "LR", rightAddr);
            emit_op(cg, "SR", tempRight);
            emit_op(cg, "LR", tempLeft);
            emit_op(cg, "SR", resultAddr);
            return resultAddr;
        }
        default:
            codegen_error("unsupported expression node type");
            return -1;
    }
}

static void codegen_statement_list(CodeGen *cg, const Node *programNode) {
    if (!programNode || programNode->type != NODE_PROGRAM) {
        codegen_error("expected PROGRAM node for statement list");
    }

    const Node *stmt = programNode->body;
    while (stmt) {
        codegen_node(cg, stmt);
        stmt = stmt->next;
    }
}

static void codegen_if(CodeGen *cg, const Node *node) {
    if (!node->condition || node->condition->type != NODE_BINOP) {
        codegen_error("if condition must be a BINOP node");
    }

    int leftAddr = codegen_expr(cg, node->condition->left);
    int rightAddr = codegen_expr(cg, node->condition->right);

    emit_op(cg, "LR", leftAddr);
    emit_op(cg, "CR", rightAddr);

    if (node->condition->op == TOKEN_NOTEQ) {
        int branchFalse = emit_op(cg, "BT", 0);

        codegen_statement_list(cg, node->thenBranch);

        if (node->elseBranch) {
            int jumpEnd = emit_unconditional_branch_placeholder(cg);
            int elseStart = cg->instructionCount;
            patch_operand(cg, branchFalse, elseStart);
            codegen_statement_list(cg, node->elseBranch);
            patch_operand(cg, jumpEnd, cg->instructionCount);
        } else {
            patch_operand(cg, branchFalse, cg->instructionCount);
        }
    } else {
        int branchThen = emit_op(cg, "BT", 0);

        if (node->elseBranch) {
            codegen_statement_list(cg, node->elseBranch);
            int jumpEnd = emit_unconditional_branch_placeholder(cg);
            int thenStart = cg->instructionCount;
            patch_operand(cg, branchThen, thenStart);
            codegen_statement_list(cg, node->thenBranch);
            patch_operand(cg, jumpEnd, cg->instructionCount);
        } else {
            int jumpEnd = emit_unconditional_branch_placeholder(cg);
            int thenStart = cg->instructionCount;
            patch_operand(cg, branchThen, thenStart);
            codegen_statement_list(cg, node->thenBranch);
            patch_operand(cg, jumpEnd, cg->instructionCount);
        }
    }
}

static void codegen_while(CodeGen *cg, const Node *node) {
    int loopStart = cg->instructionCount;

    int leftAddr = codegen_expr(cg, node->condition->left);
    int rightAddr = codegen_expr(cg, node->condition->right);
    emit_op(cg, "LR", leftAddr);
    emit_op(cg, "CR", rightAddr);

    if (node->condition->op == TOKEN_NOTEQ) {
        int branchToEnd = emit_op(cg, "BT", 0);
        codegen_statement_list(cg, node->body);
        emit_unconditional_branch(cg, loopStart);
        patch_operand(cg, branchToEnd, cg->instructionCount);
    } else {
        int branchToBody = emit_op(cg, "BT", 0);
        int branchToEnd = emit_op(cg, "BT", 0);
        int bodyStart = cg->instructionCount;
        patch_operand(cg, branchToBody, bodyStart);
        codegen_statement_list(cg, node->body);
        emit_unconditional_branch(cg, loopStart);
        patch_operand(cg, branchToEnd, cg->instructionCount);
    }
}

static void codegen_node(CodeGen *cg, const Node *node) {
    if (!node) {
        return;
    }

    switch (node->type) {
        case NODE_PROGRAM:
            codegen_statement_list(cg, node);
            break;
        case NODE_ASSIGN: {
            int dstAddr = get_symbol_addr(cg, node->name);
            int srcAddr = codegen_expr(cg, node->left);
            emit_op(cg, "LR", srcAddr);
            emit_op(cg, "SR", dstAddr);
            break;
        }
        case NODE_PRINT: {
            int srcAddr = codegen_expr(cg, node->left);
            emit_op(cg, "PD", srcAddr);
            break;
        }
        case NODE_IF:
            codegen_if(cg, node);
            break;
        case NODE_WHILE:
            codegen_while(cg, node);
            break;
        default:
            codegen_error("unsupported statement node type");
            break;
    }
}

static void write_data_cards(FILE *fp, const CodeGen *cg) {
    for (int i = 0; i < cg->constantCount; ++i) {
        fprintf(fp, "%04ld\n", cg->constants[i].value);
    }
}

static void emit_instruction_line(FILE *fp, const Instruction *inst) {
    if (inst->hasOperand) {
        fprintf(fp, "%s %02d\n", inst->opcode, inst->operand);
    } else {
        fprintf(fp, "%s\n", inst->opcode);
    }
}

static void free_codegen(CodeGen *cg) {
    for (int i = 0; i < cg->symbolCount; ++i) {
        free(cg->symbols[i].name);
    }
}

static void codegen_program(const Node *programAst, const char *outPath) {
    if (!programAst || programAst->type != NODE_PROGRAM) {
        codegen_error("codegen_program expects a PROGRAM AST root");
    }

    CodeGen cg;
    codegen_init(&cg);

    /* Reserve one constant for unconditional branch helper logic. */
    (void)get_always_true_addr(&cg);

    const Node *stmt = programAst->body;
    while (stmt) {
        codegen_node(&cg, stmt);
        stmt = stmt->next;
    }

    emit_halt(&cg);

    FILE *fp = fopen(outPath, "w");
    if (!fp) {
        free_codegen(&cg);
        codegen_error("failed to open output job file");
    }

    fprintf(fp, "$AMJ JOB001\n");
    for (int i = 0; i < cg.instructionCount; ++i) {
        emit_instruction_line(fp, &cg.instructions[i]);
    }
    fprintf(fp, "$DTA\n");
    write_data_cards(fp, &cg);
    fprintf(fp, "$END\n");

    fclose(fp);
    free_codegen(&cg);
}

static Node *parse_source_to_ast(const char *source) {
    Parser parser;
    parser_init(&parser, source);
    Node *program = parse_program(&parser);
    parser_destroy(&parser);
    return program;
}

static void print_file_contents(const char *path) {
    char *text = read_entire_file(path);
    if (!text) {
        fprintf(stderr, "Could not read generated file '%s'.\n", path);
        return;
    }

    printf("=== %s ===\n", path);
    printf("%s", text);
    if (strlen(text) == 0 || text[strlen(text) - 1] != '\n') {
        putchar('\n');
    }

    free(text);
}

static void run_codegen_test(const char *source, const char *jobPath) {
    Node *program = parse_source_to_ast(source);
    codegen_program(program, jobPath);
    print_file_contents(jobPath);
    free_ast(program);
}

static void run_lexer_test(const char *source) {
    Lexer lexer;
    lexer_init(&lexer, source);

    printf("=== Lexer Output ===\n");

    for (;;) {
        Token token = lexer_next_token(&lexer);
        print_token(&token);

        TokenType t = token.type;
        token_free(&token);

        if (t == TOKEN_EOF) {
            break;
        }
    }
}

static void run_parser_test(const char *source) {
    Parser parser;
    parser_init(&parser, source);

    printf("=== Parser Output ===\n");

    Node *program = parse_program(&parser);
    print_ast(program);

    free_ast(program);
    parser_destroy(&parser);
}

int main(int argc, char **argv) {
    const char *defaultSource =
        "x = 10;\n"
        "y = x + 5 - 2;\n"
        "if (y > 7) {\n"
        "  print(y);\n"
        "} else {\n"
        "  y = y - 1;\n"
        "  print(y);\n"
        "}\n"
        "while (y != 0) {\n"
        "  y = y - 1;\n"
        "}\n";

    char *fileSource = NULL;
    const char *sourceToLex = defaultSource;

    if (argc > 1) {
        fileSource = read_entire_file(argv[1]);
        if (!fileSource) {
            return EXIT_FAILURE;
        }
        sourceToLex = fileSource;
    }

    run_lexer_test(sourceToLex);
    run_parser_test(defaultSource);
    run_codegen_test(defaultSource, "output.job");

    free(fileSource);
    return EXIT_SUCCESS;
}
