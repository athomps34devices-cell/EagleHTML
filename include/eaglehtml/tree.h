#ifndef EAGLEHTML_TREE_H
#define EAGLEHTML_TREE_H

#include "node.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*eh_node_visit_fn)(eh_node_t *node, size_t depth, void *user_data);

/* Pre-order traversal. Return nonzero from the callback to stop traversal.
   Returns 1 when stopped by the callback, otherwise 0. */
int eh_node_walk(eh_node_t *root, eh_node_visit_fn callback, void *user_data);

eh_node_t *eh_node_parent(const eh_node_t *node);
eh_node_t *eh_node_first_child(const eh_node_t *node);
eh_node_t *eh_node_last_child(const eh_node_t *node);
eh_node_t *eh_node_next_sibling(const eh_node_t *node);
eh_node_t *eh_node_previous_sibling(const eh_node_t *node);

/* The child must be detached. These functions reject cycles and invalid
   parent/reference relationships. Return 1 on success, 0 on failure. */
int eh_node_insert_before(eh_node_t *parent, eh_node_t *reference, eh_node_t *child);
int eh_node_insert_after(eh_node_t *parent, eh_node_t *reference, eh_node_t *child);
int eh_node_replace_child(eh_node_t *parent, eh_node_t *old_child, eh_node_t *new_child);

#ifdef __cplusplus
}
#endif
#endif
