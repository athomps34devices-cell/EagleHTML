#include <eaglehtml/parser.h>
#include <eaglehtml/tokenizer.h>

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

#define EH_STACK_LIMIT 256

static char *copy_string(const char *source) {
    if (!source) {
        return NULL;
    }

    size_t length = strlen(source);
    char *copy = malloc(length + 1);

    if (!copy) {
        return NULL;
    }

    memcpy(copy, source, length + 1);
    return copy;
}

static int equal_ignore_case(const char *a, const char *b) {
    if (!a || !b) {
        return 0;
    }

    while (*a && *b) {
        if (tolower((unsigned char)*a) !=
            tolower((unsigned char)*b)) {
            return 0;
        }

        a++;
        b++;
    }

    return *a == *b;
}

static int is_void_element(const char *name) {
    static const char *names[] = {
        "area", "base", "br", "col", "embed",
        "hr", "img", "input", "link", "meta",
        "param", "source", "track", "wbr"
    };

    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (equal_ignore_case(name, names[i])) {
            return 1;
        }
    }

    return 0;
}

static char *decode_entities(const char *input) {
    size_t length = strlen(input);
    char *output = malloc(length * 4 + 1);

    if (!output) {
        return NULL;
    }

    size_t out = 0;

    for (size_t i = 0; i < length;) {
        if (input[i] != '&') {
            output[out++] = input[i++];
            continue;
        }

        const char *replacement = NULL;
        size_t consumed = 0;

        if (strncmp(input + i, "&amp;", 5) == 0) {
            replacement = "&";
            consumed = 5;
        } else if (strncmp(input + i, "&lt;", 4) == 0) {
            replacement = "<";
            consumed = 4;
        } else if (strncmp(input + i, "&gt;", 4) == 0) {
            replacement = ">";
            consumed = 4;
        } else if (strncmp(input + i, "&quot;", 6) == 0) {
            replacement = "\"";
            consumed = 6;
        } else if (strncmp(input + i, "&apos;", 6) == 0) {
            replacement = "'";
            consumed = 6;
        }

        if (replacement) {
            size_t count = strlen(replacement);
            memcpy(output + out, replacement, count);
            out += count;
            i += consumed;
            continue;
        }

        if (input[i + 1] == '#') {
            size_t j = i + 2;
            int hexadecimal = 0;

            if (j < length && (input[j] == 'x' || input[j] == 'X')) {
                hexadecimal = 1;
                j++;
            }

            uint32_t value = 0;
            size_t digits = 0;

            while (j < length) {
                unsigned char c = (unsigned char)input[j];
                unsigned int digit;

                if (c >= '0' && c <= '9') {
                    digit = c - '0';
                } else if (hexadecimal && c >= 'a' && c <= 'f') {
                    digit = c - 'a' + 10;
                } else if (hexadecimal && c >= 'A' && c <= 'F') {
                    digit = c - 'A' + 10;
                } else {
                    break;
                }

                if (value > 0x10FFFF / (hexadecimal ? 16 : 10)) {
                    value = 0x110000;
                } else {
                    value = value * (hexadecimal ? 16 : 10) + digit;
                }

                digits++;
                j++;
            }

            if (digits && j < length && input[j] == ';') {
                if (value <= 0x7F) {
                    output[out++] = (char)value;
                } else if (value <= 0x7FF) {
                    output[out++] = (char)(0xC0 | (value >> 6));
                    output[out++] = (char)(0x80 | (value & 0x3F));
                } else if (value <= 0xFFFF &&
                           !(value >= 0xD800 && value <= 0xDFFF)) {
                    output[out++] = (char)(0xE0 | (value >> 12));
                    output[out++] = (char)(0x80 | ((value >> 6) & 0x3F));
                    output[out++] = (char)(0x80 | (value & 0x3F));
                } else if (value <= 0x10FFFF) {
                    output[out++] = (char)(0xF0 | (value >> 18));
                    output[out++] = (char)(0x80 | ((value >> 12) & 0x3F));
                    output[out++] = (char)(0x80 | ((value >> 6) & 0x3F));
                    output[out++] = (char)(0x80 | (value & 0x3F));
                } else {
                    output[out++] = '?';
                }

                i = j + 1;
                continue;
            }
        }

        output[out++] = input[i++];
    }

    output[out] = '\0';
    return output;
}

static int attach_token_attributes(eh_node_t *node, eh_token_t *token) {
    for (eh_token_attribute_t *attribute = token->attributes;
         attribute;
         attribute = attribute->next) {
        char *name = copy_string(attribute->name);
        char *value = decode_entities(attribute->value);

        if (!name || !value) {
            free(name);
            free(value);
            return -1;
        }

        for (char *p = name; *p; p++) {
            *p = (char)tolower((unsigned char)*p);
        }

        int result = eh_node_set_attribute(node, name, value);

        free(name);
        free(value);

        if (result != 0) {
            return -1;
        }
    }

    return 0;
}

static int append_text(eh_node_t *parent, const char *text) {
    if (!text || !*text) {
        return 0;
    }

    char *decoded = decode_entities(text);

    if (!decoded) {
        return -1;
    }

    eh_node_t *node = eh_node_create(EH_NODE_TEXT, NULL);

    if (!node) {
        free(decoded);
        return -1;
    }

    node->text = decoded;

    if (eh_node_append_child(parent, node) != 0) {
        eh_node_destroy(node);
        return -1;
    }

    return 0;
}

static void normalize_tag_name(char *name) {
    if (!name) {
        return;
    }

    for (char *p = name; *p; p++) {
        *p = (char)tolower((unsigned char)*p);
    }
}

eh_node_t *eh_parse(
    const char *html,
    size_t length,
    eh_parse_result_t *result
) {
    if (result) {
        result->error_count = 0;
        result->node_count = 0;
    }

    if (!html) {
        return NULL;
    }

    eh_node_t *document = eh_node_create(EH_NODE_DOCUMENT, "#document");

    if (!document) {
        return NULL;
    }

    eh_node_t *stack[EH_STACK_LIMIT];
    size_t stack_size = 1;

    stack[0] = document;

    eh_tokenizer_t tokenizer;
    eh_tokenizer_init(&tokenizer, html, length);

    for (;;) {
        eh_token_t token;

        if (eh_tokenizer_next(&tokenizer, &token) != 0) {
            if (result) {
                result->error_count++;
            }

            eh_node_destroy(document);
            return NULL;
        }

        if (token.type == EH_TOKEN_EOF) {
            eh_token_destroy(&token);
            break;
        }

        eh_node_t *current = stack[stack_size - 1];

        if (token.type == EH_TOKEN_TEXT) {
            if (append_text(current, token.data) != 0) {
                eh_token_destroy(&token);
                eh_node_destroy(document);
                return NULL;
            }

            if (result) {
                result->node_count++;
            }
        } else if (token.type == EH_TOKEN_COMMENT ||
                   token.type == EH_TOKEN_DOCTYPE) {
            eh_node_type_t type =
                token.type == EH_TOKEN_COMMENT
                    ? EH_NODE_COMMENT
                    : EH_NODE_DOCTYPE;

            eh_node_t *node = eh_node_create(type, NULL);

            if (!node || eh_node_set_text(node, token.data ? token.data : "") != 0 ||
                eh_node_append_child(current, node) != 0) {
                eh_node_destroy(node);
                eh_token_destroy(&token);
                eh_node_destroy(document);
                return NULL;
            }

            if (result) {
                result->node_count++;
            }
        } else if (token.type == EH_TOKEN_START_TAG) {
            normalize_tag_name(token.name);

            eh_node_t *node = eh_node_create(EH_NODE_ELEMENT, token.name);

            if (!node || attach_token_attributes(node, &token) != 0 ||
                eh_node_append_child(current, node) != 0) {
                eh_node_destroy(node);
                eh_token_destroy(&token);
                eh_node_destroy(document);
                return NULL;
            }

            if (result) {
                result->node_count++;
            }

            if (!token.self_closing &&
                !is_void_element(token.name)) {
                if (stack_size >= EH_STACK_LIMIT) {
                    if (result) {
                        result->error_count++;
                    }
                } else {
                    stack[stack_size++] = node;
                }
            }
        } else if (token.type == EH_TOKEN_END_TAG) {
            normalize_tag_name(token.name);

            size_t match = stack_size;

            while (match > 1) {
                match--;

                if (equal_ignore_case(stack[match]->name, token.name)) {
                    stack_size = match;
                    break;
                }
            }

            if (match == 1 &&
                !equal_ignore_case(stack[match]->name, token.name) &&
                result) {
                result->error_count++;
            }
        }

        eh_token_destroy(&token);
    }

    return document;
}

eh_node_t *eh_parse_string(
    const char *html,
    eh_parse_result_t *result
) {
    if (!html) {
        return NULL;
    }

    return eh_parse(html, strlen(html), result);
}