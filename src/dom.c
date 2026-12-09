#include <eaglehtml/dom.h>

#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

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

static int class_contains(
    const char *classes,
    const char *class_name
) {
    if (!classes || !class_name || !*class_name) {
        return 0;
    }

    size_t target_length = strlen(class_name);
    const char *position = classes;

    while (*position) {
        while (*position && isspace((unsigned char)*position)) {
            position++;
        }

        const char *start = position;

        while (*position && !isspace((unsigned char)*position)) {
            position++;
        }

        if ((size_t)(position - start) == target_length &&
            memcmp(start, class_name, target_length) == 0) {
            return 1;
        }
    }

    return 0;
}

eh_node_t *eh_node_get_element_by_id(
    const eh_node_t *root,
    const char *id
) {
    if (!root || !id) {
        return NULL;
    }

    if (root->type == EH_NODE_ELEMENT) {
        const char *node_id = eh_node_get_attribute(root, "id");

        if (node_id && strcmp(node_id, id) == 0) {
            return (eh_node_t *)root;
        }
    }

    for (const eh_node_t *child = root->first_child;
         child;
         child = child->next_sibling) {
        eh_node_t *found = eh_node_get_element_by_id(child, id);

        if (found) {
            return found;
        }
    }

    return NULL;
}

static size_t collect_by_tag(
    const eh_node_t *node,
    const char *name,
    eh_node_t **results,
    size_t capacity,
    size_t count
) {
    for (const eh_node_t *child = node->first_child;
         child;
         child = child->next_sibling) {
        if (child->type == EH_NODE_ELEMENT &&
            (strcmp(name, "*") == 0 ||
             equal_ignore_case(child->name, name))) {
            if (results && count < capacity) {
                results[count] = (eh_node_t *)child;
            }

            count++;
        }

        count = collect_by_tag(
            child,
            name,
            results,
            capacity,
            count
        );
    }

    return count;
}

size_t eh_node_get_elements_by_tag_name(
    const eh_node_t *root,
    const char *name,
    eh_node_t **results,
    size_t capacity
) {
    if (!root || !name || !*name) {
        return 0;
    }

    return collect_by_tag(root, name, results, capacity, 0);
}

static size_t collect_by_class(
    const eh_node_t *node,
    const char *class_name,
    eh_node_t **results,
    size_t capacity,
    size_t count
) {
    for (const eh_node_t *child = node->first_child;
         child;
         child = child->next_sibling) {
        if (child->type == EH_NODE_ELEMENT) {
            const char *classes =
                eh_node_get_attribute(child, "class");

            if (class_contains(classes, class_name)) {
                if (results && count < capacity) {
                    results[count] = (eh_node_t *)child;
                }

                count++;
            }
        }

        count = collect_by_class(
            child,
            class_name,
            results,
            capacity,
            count
        );
    }

    return count;
}

size_t eh_node_get_elements_by_class_name(
    const eh_node_t *root,
    const char *class_name,
    eh_node_t **results,
    size_t capacity
) {
    if (!root || !class_name || !*class_name) {
        return 0;
    }

    for (const char *p = class_name; *p; p++) {
        if (isspace((unsigned char)*p)) {
            return 0;
        }
    }

    return collect_by_class(
        root,
        class_name,
        results,
        capacity,
        0
    );
}

static size_t text_content_length(const eh_node_t *node) {
    if (!node) {
        return 0;
    }

    if (node->type == EH_NODE_TEXT) {
        return node->text ? strlen(node->text) : 0;
    }

    size_t length = 0;

    for (const eh_node_t *child = node->first_child;
         child;
         child = child->next_sibling) {
        size_t child_length = text_content_length(child);

        if (child_length > SIZE_MAX - length) {
            return SIZE_MAX;
        }

        length += child_length;
    }

    return length;
}

static void copy_text_content(
    const eh_node_t *node,
    char *output,
    size_t *position
) {
    if (!node) {
        return;
    }

    if (node->type == EH_NODE_TEXT) {
        if (node->text) {
            size_t length = strlen(node->text);

            memcpy(output + *position, node->text, length);
            *position += length;
        }

        return;
    }

    for (const eh_node_t *child = node->first_child;
         child;
         child = child->next_sibling) {
        copy_text_content(child, output, position);
    }
}

char *eh_node_get_text_content(const eh_node_t *node) {
    if (!node) {
        return NULL;
    }

    size_t length = text_content_length(node);

    if (length == SIZE_MAX) {
        return NULL;
    }

    char *text = malloc(length + 1);

    if (!text) {
        return NULL;
    }

    size_t position = 0;

    copy_text_content(node, text, &position);

    text[position] = '\0';

    return text;
}