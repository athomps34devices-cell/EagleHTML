#include <eaglehtml/serialize.h>

#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} eh_string_t;

static int reserve(eh_string_t *string, size_t additional) {
    if (additional > SIZE_MAX - string->length - 1) {
        return -1;
    }

    size_t required = string->length + additional + 1;

    if (required <= string->capacity) {
        return 0;
    }

    size_t capacity = string->capacity ? string->capacity : 128;

    while (capacity < required) {
        if (capacity > SIZE_MAX / 2) {
            capacity = required;
            break;
        }

        capacity *= 2;
    }

    char *data = realloc(string->data, capacity);

    if (!data) {
        return -1;
    }

    string->data = data;
    string->capacity = capacity;

    return 0;
}

static int append_n(eh_string_t *string, const char *data, size_t length) {
    if (!data || reserve(string, length) != 0) {
        return -1;
    }

    memcpy(string->data + string->length, data, length);

    string->length += length;
    string->data[string->length] = '\0';

    return 0;
}

static int append(eh_string_t *string, const char *data) {
    if (!data) {
        return -1;
    }

    return append_n(string, data, strlen(data));
}

static int append_escaped(
    eh_string_t *string,
    const char *text,
    int attribute
) {
    if (!text) {
        return 0;
    }

    for (const char *p = text; *p; p++) {
        const char *replacement = NULL;

        switch (*p) {
            case '&':
                replacement = "&amp;";
                break;

            case '<':
                replacement = "&lt;";
                break;

            case '>':
                replacement = "&gt;";
                break;

            case '"':
                if (attribute) {
                    replacement = "&quot;";
                }
                break;
        }

        if (replacement) {
            if (append(string, replacement) != 0) {
                return -1;
            }
        } else if (append_n(string, p, 1) != 0) {
            return -1;
        }
    }

    return 0;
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
    static const char *void_elements[] = {
        "area",
        "base",
        "br",
        "col",
        "embed",
        "hr",
        "img",
        "input",
        "link",
        "meta",
        "param",
        "source",
        "track",
        "wbr"
    };

    for (size_t i = 0;
         i < sizeof(void_elements) / sizeof(void_elements[0]);
         i++) {
        if (equal_ignore_case(name, void_elements[i])) {
            return 1;
        }
    }

    return 0;
}

static int serialize_node(eh_string_t *string, const eh_node_t *node) {
    if (!node) {
        return 0;
    }

    switch (node->type) {
        case EH_NODE_DOCUMENT:
            for (const eh_node_t *child = node->first_child;
                 child;
                 child = child->next_sibling) {
                if (serialize_node(string, child) != 0) {
                    return -1;
                }
            }
            return 0;

        case EH_NODE_TEXT:
            return append_escaped(string, node->text, 0);

        case EH_NODE_COMMENT:
            if (append(string, "<!--") != 0) {
                return -1;
            }

            if (append(string, node->text ? node->text : "") != 0) {
                return -1;
            }

            return append(string, "-->");

        case EH_NODE_DOCTYPE:
            if (append(string, "<!DOCTYPE ") != 0) {
                return -1;
            }

            if (append(string,
                node->name ? node->name :
                (node->text ? node->text : "html")) != 0) {
                return -1;
            }

            return append(string, ">");

        case EH_NODE_ELEMENT:
            if (!node->name) {
                return -1;
            }

            if (append(string, "<") != 0 ||
                append(string, node->name) != 0) {
                return -1;
            }

            for (const eh_attribute_t *attribute = node->attributes;
                 attribute;
                 attribute = attribute->next) {
                if (append(string, " ") != 0 ||
                    append(string, attribute->name) != 0 ||
                    append(string, "=\"") != 0 ||
                    append_escaped(
                        string,
                        attribute->value,
                        1
                    ) != 0 ||
                    append(string, "\"") != 0) {
                    return -1;
                }
            }

            if (append(string, ">") != 0) {
                return -1;
            }

            if (is_void_element(node->name)) {
                return 0;
            }

            for (const eh_node_t *child = node->first_child;
                 child;
                 child = child->next_sibling) {
                if (serialize_node(string, child) != 0) {
                    return -1;
                }
            }

            if (append(string, "</") != 0 ||
                append(string, node->name) != 0 ||
                append(string, ">") != 0) {
                return -1;
            }

            return 0;
    }

    return -1;
}

char *eh_node_to_html(const eh_node_t *node) {
    if (!node) {
        return NULL;
    }

    eh_string_t string = {0};

    if (serialize_node(&string, node) != 0) {
        free(string.data);
        return NULL;
    }

    if (!string.data) {
        string.data = malloc(1);

        if (!string.data) {
            return NULL;
        }

        string.data[0] = '\0';
    }

    return string.data;
}