#ifndef EAGLEHTML_DOM_H
#define EAGLEHTML_DOM_H

#include <stddef.h>
#include "node.h"

eh_node_t *eh_node_get_element_by_id(
    const eh_node_t *root,
    const char *id
);

size_t eh_node_get_elements_by_tag_name(
    const eh_node_t *root,
    const char *name,
    eh_node_t **results,
    size_t capacity
);

size_t eh_node_get_elements_by_class_name(
    const eh_node_t *root,
    const char *class_name,
    eh_node_t **results,
    size_t capacity
);

char *eh_node_get_text_content(const eh_node_t *node);

#endif