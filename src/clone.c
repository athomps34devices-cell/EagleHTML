#include <eaglehtml/node.h>

#include <stdlib.h>
#include <string.h>

static char *duplicate_string(const char *source) {
    if (!source) {
        return NULL;
    }

    size_t length = strlen(source) + 1;
    char *copy = malloc(length);

    if (!copy) {
        return NULL;
    }

    memcpy(copy, source, length);
    return copy;
}

static int clone_attributes(
    eh_node_t *destination,
    const eh_node_t *source
) {
    eh_attribute_t **tail = &destination->attributes;

    for (const eh_attribute_t *attribute = source->attributes;
         attribute;
         attribute = attribute->next) {

        eh_attribute_t *copy = malloc(sizeof(eh_attribute_t));

        if (!copy) {
            return -1;
        }

        copy->name = duplicate_string(attribute->name);
        copy->value = duplicate_string(attribute->value);
        copy->next = NULL;

        if (!copy->name || !copy->value) {
            free(copy->name);
            free(copy->value);
            free(copy);
            return -1;
        }

        *tail = copy;
        tail = &copy->next;
    }

    return 0;
}

eh_node_t *eh_node_clone(const eh_node_t *node) {
    if (!node) {
        return NULL;
    }

    eh_node_t *copy = eh_node_create(node->type, node->name);

    if (!copy) {
        return NULL;
    }

    if (node->text && eh_node_set_text(copy, node->text) != 0) {
        eh_node_destroy(copy);
        return NULL;
    }

    if (clone_attributes(copy, node) != 0) {
        eh_node_destroy(copy);
        return NULL;
    }

    for (const eh_node_t *child = node->first_child;
         child;
         child = child->next_sibling) {

        eh_node_t *child_copy = eh_node_clone(child);

        if (!child_copy) {
            eh_node_destroy(copy);
            return NULL;
        }

        if (eh_node_append_child(copy, child_copy) != 0) {
            eh_node_destroy(child_copy);
            eh_node_destroy(copy);
            return NULL;
        }
    }

    return copy;
}