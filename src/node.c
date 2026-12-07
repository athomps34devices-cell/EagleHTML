#include <eaglehtml/node.h>

#include <stdlib.h>
#include <string.h>
#include <ctype.h>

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

eh_node_t *eh_node_create(eh_node_type_t type, const char *name) {
    eh_node_t *node = calloc(1, sizeof(eh_node_t));

    if (!node) {
        return NULL;
    }

    node->type = type;

    if (name) {
        node->name = copy_string(name);

        if (!node->name) {
            free(node);
            return NULL;
        }
    }

    return node;
}

void eh_node_destroy(eh_node_t *node) {
    if (!node) {
        return;
    }

    eh_node_t *child = node->first_child;

    while (child) {
        eh_node_t *next = child->next_sibling;
        child->parent = NULL;
        child->next_sibling = NULL;
        child->previous_sibling = NULL;
        eh_node_destroy(child);
        child = next;
    }

    eh_attribute_t *attribute = node->attributes;

    while (attribute) {
        eh_attribute_t *next = attribute->next;

        free(attribute->name);
        free(attribute->value);
        free(attribute);

        attribute = next;
    }

    free(node->name);
    free(node->text);
    free(node);
}

int eh_node_append_child(eh_node_t *parent, eh_node_t *child) {
    if (!parent || !child || parent == child || child->parent) {
        return -1;
    }

    for (eh_node_t *ancestor = parent; ancestor; ancestor = ancestor->parent) {
        if (ancestor == child) {
            return -1;
        }
    }

    child->parent = parent;
    child->previous_sibling = parent->last_child;
    child->next_sibling = NULL;

    if (parent->last_child) {
        parent->last_child->next_sibling = child;
    } else {
        parent->first_child = child;
    }

    parent->last_child = child;

    return 0;
}

int eh_node_remove_child(eh_node_t *parent, eh_node_t *child) {
    if (!parent || !child || child->parent != parent) {
        return -1;
    }

    if (child->previous_sibling) {
        child->previous_sibling->next_sibling = child->next_sibling;
    } else {
        parent->first_child = child->next_sibling;
    }

    if (child->next_sibling) {
        child->next_sibling->previous_sibling = child->previous_sibling;
    } else {
        parent->last_child = child->previous_sibling;
    }

    child->parent = NULL;
    child->previous_sibling = NULL;
    child->next_sibling = NULL;

    return 0;
}

int eh_node_set_text(eh_node_t *node, const char *text) {
    if (!node || !text) {
        return -1;
    }

    char *copy = copy_string(text);

    if (!copy) {
        return -1;
    }

    free(node->text);
    node->text = copy;

    return 0;
}

int eh_node_set_attribute(
    eh_node_t *node,
    const char *name,
    const char *value
) {
    if (!node || node->type != EH_NODE_ELEMENT || !name || !value) {
        return -1;
    }

    for (eh_attribute_t *attribute = node->attributes;
         attribute;
         attribute = attribute->next) {
        if (equal_ignore_case(attribute->name, name)) {
            char *copy = copy_string(value);

            if (!copy) {
                return -1;
            }

            free(attribute->value);
            attribute->value = copy;

            return 0;
        }
    }

    eh_attribute_t *attribute = calloc(1, sizeof(eh_attribute_t));

    if (!attribute) {
        return -1;
    }

    attribute->name = copy_string(name);
    attribute->value = copy_string(value);

    if (!attribute->name || !attribute->value) {
        free(attribute->name);
        free(attribute->value);
        free(attribute);
        return -1;
    }

    if (!node->attributes) {
        node->attributes = attribute;
    } else {
        eh_attribute_t *last = node->attributes;

        while (last->next) {
            last = last->next;
        }

        last->next = attribute;
    }

    return 0;
}

const char *eh_node_get_attribute(
    const eh_node_t *node,
    const char *name
) {
    if (!node || !name) {
        return NULL;
    }

    for (const eh_attribute_t *attribute = node->attributes;
         attribute;
         attribute = attribute->next) {
        if (equal_ignore_case(attribute->name, name)) {
            return attribute->value;
        }
    }

    return NULL;
}

eh_node_t *eh_node_find_first(const eh_node_t *node, const char *name) {
    if (!node || !name) {
        return NULL;
    }

    for (eh_node_t *child = node->first_child;
         child;
         child = child->next_sibling) {
        if (child->type == EH_NODE_ELEMENT &&
            equal_ignore_case(child->name, name)) {
            return child;
        }

        eh_node_t *found = eh_node_find_first(child, name);

        if (found) {
            return found;
        }
    }

    return NULL;
}