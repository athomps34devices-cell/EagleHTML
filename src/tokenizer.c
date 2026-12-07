#include <eaglehtml/tokenizer.h>

#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static char *copy_range(const char *input, size_t start, size_t end) {
    if (end < start) {
        return NULL;
    }

    size_t length = end - start;
    char *output = malloc(length + 1);

    if (!output) {
        return NULL;
    }

    memcpy(output, input + start, length);
    output[length] = '\0';

    return output;
}

static int is_space(char c) {
    return c == ' ' || c == '\t' || c == '\n' ||
           c == '\r' || c == '\f';
}

static void skip_spaces(eh_tokenizer_t *tokenizer) {
    while (tokenizer->position < tokenizer->length &&
           is_space(tokenizer->input[tokenizer->position])) {
        tokenizer->position++;
    }
}

static int starts_with(
    const eh_tokenizer_t *tokenizer,
    const char *text
) {
    size_t length = strlen(text);

    if (tokenizer->position + length > tokenizer->length) {
        return 0;
    }

    for (size_t i = 0; i < length; i++) {
        if (tolower((unsigned char)tokenizer->input[tokenizer->position + i]) !=
            tolower((unsigned char)text[i])) {
            return 0;
        }
    }

    return 1;
}

static void free_attributes(eh_token_attribute_t *attribute) {
    while (attribute) {
        eh_token_attribute_t *next = attribute->next;

        free(attribute->name);
        free(attribute->value);
        free(attribute);

        attribute = next;
    }
}

void eh_token_destroy(eh_token_t *token) {
    if (!token) {
        return;
    }

    free(token->name);
    free(token->data);
    free_attributes(token->attributes);

    memset(token, 0, sizeof(*token));
}

void eh_tokenizer_init(
    eh_tokenizer_t *tokenizer,
    const char *input,
    size_t length
) {
    if (!tokenizer) {
        return;
    }

    tokenizer->input = input;
    tokenizer->length = input ? length : 0;
    tokenizer->position = 0;
}

static int parse_attribute(
    eh_tokenizer_t *tokenizer,
    eh_token_t *token
) {
    skip_spaces(tokenizer);

    if (tokenizer->position >= tokenizer->length) {
        return 0;
    }

    char current = tokenizer->input[tokenizer->position];

    if (current == '>' || current == '/') {
        return 0;
    }

    size_t start = tokenizer->position;

    while (tokenizer->position < tokenizer->length) {
        current = tokenizer->input[tokenizer->position];

        if (is_space(current) || current == '=' ||
            current == '>' || current == '/') {
            break;
        }

        tokenizer->position++;
    }

    if (tokenizer->position == start) {
        tokenizer->position++;
        return 1;
    }

    eh_token_attribute_t *attribute = calloc(1, sizeof(*attribute));

    if (!attribute) {
        return -1;
    }

    attribute->name = copy_range(
        tokenizer->input,
        start,
        tokenizer->position
    );

    skip_spaces(tokenizer);

    if (tokenizer->position < tokenizer->length &&
        tokenizer->input[tokenizer->position] == '=') {
        tokenizer->position++;
        skip_spaces(tokenizer);

        if (tokenizer->position < tokenizer->length) {
            char quote = tokenizer->input[tokenizer->position];

            if (quote == '"' || quote == '\'') {
                tokenizer->position++;
                start = tokenizer->position;

                while (tokenizer->position < tokenizer->length &&
                       tokenizer->input[tokenizer->position] != quote) {
                    tokenizer->position++;
                }

                attribute->value = copy_range(
                    tokenizer->input,
                    start,
                    tokenizer->position
                );

                if (tokenizer->position < tokenizer->length) {
                    tokenizer->position++;
                }
            } else {
                start = tokenizer->position;

                while (tokenizer->position < tokenizer->length) {
                    current = tokenizer->input[tokenizer->position];

                    if (is_space(current) || current == '>') {
                        break;
                    }

                    tokenizer->position++;
                }

                attribute->value = copy_range(
                    tokenizer->input,
                    start,
                    tokenizer->position
                );
            }
        }
    } else {
        attribute->value = copy_range("", 0, 0);
    }

    if (!attribute->name || !attribute->value) {
        free(attribute->name);
        free(attribute->value);
        free(attribute);
        return -1;
    }

    if (!token->attributes) {
        token->attributes = attribute;
    } else {
        eh_token_attribute_t *last = token->attributes;

        while (last->next) {
            last = last->next;
        }

        last->next = attribute;
    }

    return 1;
}

int eh_tokenizer_next(eh_tokenizer_t *tokenizer, eh_token_t *token) {
    if (!tokenizer || !token || !tokenizer->input) {
        return -1;
    }

    memset(token, 0, sizeof(*token));

    if (tokenizer->position >= tokenizer->length) {
        token->type = EH_TOKEN_EOF;
        return 0;
    }

    size_t start = tokenizer->position;

    if (tokenizer->input[tokenizer->position] != '<') {
        while (tokenizer->position < tokenizer->length &&
               tokenizer->input[tokenizer->position] != '<') {
            tokenizer->position++;
        }

        token->type = EH_TOKEN_TEXT;
        token->data = copy_range(
            tokenizer->input,
            start,
            tokenizer->position
        );

        return token->data ? 0 : -1;
    }

    if (starts_with(tokenizer, "<!--")) {
        tokenizer->position += 4;
        start = tokenizer->position;

        while (tokenizer->position + 2 < tokenizer->length &&
               !(tokenizer->input[tokenizer->position] == '-' &&
                 tokenizer->input[tokenizer->position + 1] == '-' &&
                 tokenizer->input[tokenizer->position + 2] == '>')) {
            tokenizer->position++;
        }

        token->type = EH_TOKEN_COMMENT;
        token->data = copy_range(
            tokenizer->input,
            start,
            tokenizer->position
        );

        if (tokenizer->position + 2 < tokenizer->length) {
            tokenizer->position += 3;
        }

        return token->data ? 0 : -1;
    }

    if (starts_with(tokenizer, "<!doctype")) {
        tokenizer->position += 9;
        skip_spaces(tokenizer);

        start = tokenizer->position;

        while (tokenizer->position < tokenizer->length &&
               tokenizer->input[tokenizer->position] != '>') {
            tokenizer->position++;
        }

        token->type = EH_TOKEN_DOCTYPE;
        token->data = copy_range(
            tokenizer->input,
            start,
            tokenizer->position
        );

        if (tokenizer->position < tokenizer->length) {
            tokenizer->position++;
        }

        return token->data ? 0 : -1;
    }

    tokenizer->position++;

    if (tokenizer->position < tokenizer->length &&
        tokenizer->input[tokenizer->position] == '/') {
        tokenizer->position++;
        token->type = EH_TOKEN_END_TAG;
    } else {
        token->type = EH_TOKEN_START_TAG;
    }

    skip_spaces(tokenizer);
    start = tokenizer->position;

    while (tokenizer->position < tokenizer->length) {
        char current = tokenizer->input[tokenizer->position];

        if (is_space(current) || current == '>' || current == '/') {
            break;
        }

        tokenizer->position++;
    }

    if (tokenizer->position == start) {
        token->type = EH_TOKEN_TEXT;
        token->data = copy_range("<", 0, 1);
        return token->data ? 0 : -1;
    }

    token->name = copy_range(
        tokenizer->input,
        start,
        tokenizer->position
    );

    if (!token->name) {
        return -1;
    }

    if (token->type == EH_TOKEN_START_TAG) {
        while (tokenizer->position < tokenizer->length) {
            skip_spaces(tokenizer);

            if (tokenizer->position >= tokenizer->length) {
                break;
            }

            char current = tokenizer->input[tokenizer->position];

            if (current == '>') {
                tokenizer->position++;
                break;
            }

            if (current == '/' &&
                tokenizer->position + 1 < tokenizer->length &&
                tokenizer->input[tokenizer->position + 1] == '>') {
                token->self_closing = 1;
                tokenizer->position += 2;
                break;
            }

            int result = parse_attribute(tokenizer, token);

            if (result < 0) {
                eh_token_destroy(token);
                return -1;
            }
        }
    } else {
        while (tokenizer->position < tokenizer->length &&
               tokenizer->input[tokenizer->position] != '>') {
            tokenizer->position++;
        }

        if (tokenizer->position < tokenizer->length) {
            tokenizer->position++;
        }
    }

    return 0;
}