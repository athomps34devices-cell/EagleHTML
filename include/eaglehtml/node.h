#ifndef EAGLEHTML_NODE_H
#define EAGLEHTML_NODE_H

#include <stddef.h>

typedef enum {
    EH_NODE_DOCUMENT,
    EH_NODE_ELEMENT,
    EH_NODE_TEXT,
    EH_NODE_COMMENT,
    EH_NODE_DOCTYPE
} eh_node_type_t;

typedef struct eh_attribute {
    char *name;
    char *value;
    struct eh_attribute *next;
} eh_attribute_t;

typedef struct eh_node {
    eh_node_type_t type;
    char *name;
    char *text;
    eh_attribute_t *attributes;
    struct eh_node *parent;
    struct eh_node *first_child;
    struct eh_node *last_child;
    struct eh_node *previous_sibling;
    struct eh_node *next_sibling;
} eh_node_t;

eh_node_t *eh_node_create(eh_node_type_t type, const char *name);
void eh_node_destroy(eh_node_t *node);
eh_node_t *eh_node_clone(const eh_node_t *node);

int eh_node_append_child(eh_node_t *parent, eh_node_t *child);
int eh_node_remove_child(eh_node_t *parent, eh_node_t *child);

int eh_node_set_text(eh_node_t *node, const char *text);

int eh_node_set_attribute(
    eh_node_t *node,
    const char *name,
    const char *value
);

const char *eh_node_get_attribute(
    const eh_node_t *node,
    const char *name
);

eh_node_t *eh_node_find_first(
    const eh_node_t *node,
    const char *name
);

#endif