#ifndef EAGLEHTML_TOKENIZER_H
#define EAGLEHTML_TOKENIZER_H

#include <stddef.h>

typedef enum {
    EH_TOKEN_EOF = 0,
    EH_TOKEN_START_TAG,
    EH_TOKEN_END_TAG,
    EH_TOKEN_TEXT,
    EH_TOKEN_COMMENT,
    EH_TOKEN_DOCTYPE
} eh_token_type_t;

typedef struct eh_token_attribute {
    char *name;
    char *value;
    struct eh_token_attribute *next;
} eh_token_attribute_t;

typedef struct {
    eh_token_type_t type;
    char *name;
    char *data;
    eh_token_attribute_t *attributes;
    int self_closing;
} eh_token_t;

typedef struct {
    const char *input;
    size_t length;
    size_t position;
} eh_tokenizer_t;

void eh_tokenizer_init(
    eh_tokenizer_t *tokenizer,
    const char *input,
    size_t length
);

int eh_tokenizer_next(eh_tokenizer_t *tokenizer, eh_token_t *token);

void eh_token_destroy(eh_token_t *token);

#endif