nclude <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

#define MAX_TOKENS 100
#define MAX_STR_LEN 60

#define DBG_PRINT 0
#define DBG(fmt, ...) do {            \
    if (DBG_PRINT) {                  \
        printf("\ndbg %d: ", __LINE__); \
        printf(fmt, ##__VA_ARGS__);     \
    }                                 \
} while (0)

#define ERROR(fmt, ...) do { \
    printf("\nERROR: at line: %d ", __LINE__);\
    printf(fmt, ##__VA_ARGS__); \
    exit(EXIT_FAILURE); \
} while(0)

typedef char bool;
typedef enum bool_val{
    FALSE,    TRUE = !FALSE
} bool_val;

typedef enum {
    TYPE,
    DECLARATOR,
    IDENTIFIER,
} type_t;

typedef struct {
    char type;
    char string[MAX_STR_LEN];
} token_t;

token_t tok_stack[MAX_TOKENS] = {0};
int tok_stack_size = 0;

char *decl_0 = "int a;";
char * decl_1 = "void (*signal(int sig, void (*func)(int)) ) (int);";
char *decl_2 = "char *(*c[10])(int **p);";
char *decl_3 = "char* const *(*next)();";

int parse_identifier(char *pos, token_t *tok) {
    int ident_len = 0;
    for (; isalnum(*pos); ident_len++, pos++) {
        tok->string[ident_len] = *pos;
    }
    strcpy(&tok->string[ident_len], " is");
    
    return ident_len;
}

int parse_alnum(char *pos, token_t *tok) {
    int parsed_chars = 0;
    if (strncmp(pos, "void", strlen("void")) == 0) {
        tok->type = TYPE;
        strcpy(tok->string, "void");
        parsed_chars = strlen("void");
    }
    else if (strncmp(pos, "char", strlen("char")) == 0) {
        tok->type = TYPE;
        strcpy(tok->string, "a char");
        parsed_chars = strlen("char");
    }
    else if (strncmp(pos, "short", strlen("short")) == 0) {
        tok->type = TYPE;
        strcpy(tok->string, "a short");
        parsed_chars = strlen("short");
    }
    else if (strncmp(pos, "int", strlen("int")) == 0) {
        tok->type = TYPE;
        strcpy(tok->string, "an int");
        parsed_chars = strlen("int");
    }
    else if (strncmp(pos, "long", strlen("long")) == 0) {
        tok->type = TYPE;
        strcpy(tok->string, "a long");
        parsed_chars = strlen("long");
    }
    else if (strncmp(pos, "const", strlen("const")) == 0) {
        tok->type = DECLARATOR;
        strcpy(tok->string, "a read only");
        parsed_chars = strlen("const");
    }
    else {
        tok->type = IDENTIFIER;
        parsed_chars = parse_identifier(pos, tok);
    }
    
    return parsed_chars;
}

// returns -1 when parsed ';' of '\0'
void get_next_tok(char **pos, token_t *tok) {
    /* consume white space */
    while (' ' == **pos) (*pos)++;
    memset(tok, 0, sizeof(*tok));
    
    int parsed_chars = 0;
    if (isalnum(**pos)) {
        parsed_chars = parse_alnum(*pos, tok);
    } 
    else if (('\0' == **pos) ||
             (';' == **pos)) {
        parsed_chars = -1;
    }
    else {
        tok->type = **pos;
        parsed_chars = 1;
    }
    
    *pos += parsed_chars;
}

void tok_stack_push(token_t *tok) {
    tok_stack[tok_stack_size++] = *tok;
}

token_t tok_stack_pop(void) {
    return tok_stack[--tok_stack_size];
}

token_t tok_stack_peek(void) {
    return tok_stack[tok_stack_size - 1];
}

void read_to_ident(char **pos, token_t *tok){
    bool is_tok_identifier = FALSE;
    do {
        get_next_tok(pos, tok);
        is_tok_identifier = tok->type == IDENTIFIER;
        if (!is_tok_identifier) {
            tok_stack_push(tok);
        }
    } while (!is_tok_identifier);
    printf("%s ", tok->string); 
}

void handle_array(char **pos) {
    char arr_elements[MAX_STR_LEN];
    int i = 0;
    for (; isdigit(**pos); i++, (*pos)++) {
        arr_elements[i] = **pos;
    }
    arr_elements[++i] = '\0';
    DBG("*pos: %s", *pos);
    (*pos)++;
    
    printf("an array of %d ", atoi(arr_elements));
}

int handle_func(char **pos) {
#define PAREN_STACK_CAP 8
    int ret = -1;
    bool done_processing = FALSE;
    char paren_stack[PAREN_STACK_CAP] = {0};
    int paren_stack_size = 0;
    while (!done_processing) {
        DBG("*pos: %s", *pos);
        if ((**pos == '(') ||
            (**pos == '[') ||
            (**pos == '{')) {
            paren_stack[paren_stack_size++] = **pos;
            (*pos)++;
            continue;
        }
        DBG("*pos: %s", *pos);
        if ((**pos != ')') &&
            (**pos != ']') &&
            (**pos != '}')) {
            (*pos)++;
            continue;
        }
        DBG("*pos: %s", *pos);    
        bool is_balanced_paren = FALSE;
        switch (**pos) {
            case ')':
                if (!paren_stack_size){
                    printf("a function returning ");
                    done_processing = TRUE;
                    continue;
                }
                is_balanced_paren = paren_stack[paren_stack_size - 1] == '(';
                break;
            case ']':
                is_balanced_paren = paren_stack[paren_stack_size - 1] == '[';
                break;
            case '}':
                is_balanced_paren = paren_stack[paren_stack_size - 1] == '{';
                break;
        }
        
        if (is_balanced_paren) {
            paren_stack_size--;
            (*pos)++;
        }
        else {
            done_processing = TRUE;
            ret = 0;
        }
    }
    
    return ret;
}

bool is_array = FALSE;
void handle_pointer(token_t *tok) {
    if (is_array) {
        printf("pointers to ");
        is_array = FALSE;
    } else {
        printf("a pointer to ");
    }
    // TODO: try to diferentiat between when should 'a pointer to ' be printed and when 'pointer to ' be printed.
}

void deal_with_declarator(char **pos, token_t *tok) {
    get_next_tok(pos, tok);
    DBG("*pos: %s, tok->type: %c", *pos, tok->type);
    switch (tok->type) {
        case '[':
            handle_array(pos);
            get_next_tok(pos, tok);
            is_array = TRUE;
            break;
        case '(':
            handle_func(pos);
            get_next_tok(pos, tok);
            DBG("*pos: %s, tok->type: %c", *pos, tok->type);
            break;
    }
    DBG("*pos: %s", *pos);    
    while (tok_stack_size) {
        token_t stack_tok = tok_stack_pop();
        DBG("stack_tok.type: %c, stac_tok.string: %s", stack_tok.type, stack_tok.string);
        switch (stack_tok.type) {
            case '*':
                handle_pointer(tok);
                break;
            case '(':
                /* breaks if next token isn't ')' */
                if (tok->type != ')') {
                    ERROR("Next expected token was: ), but got: %c", tok->type);
                }
                deal_with_declarator(pos, tok);
                break;
            default:
                printf("%s ", stack_tok.string);
        }
    }
}

int main() {
    token_t tok = {0};
    char *pos = decl_2;
    read_to_ident(&pos, &tok);
    DBG("*pos: %s\n", pos);
    deal_with_declarator(&pos, &tok);
    return 0;
}
