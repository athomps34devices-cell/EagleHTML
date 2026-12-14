#include "eaglehtml/tree.h"

static int is_ancestor(const eh_node_t *candidate, const eh_node_t *node) {
    const eh_node_t *p;
    for (p = node; p; p = p->parent) {
        if (p == candidate) return 1;
    }
    return 0;
}

static int is_child_of(const eh_node_t *parent, const eh_node_t *child) {
    const eh_node_t *p;
    for (p = parent ? parent->first_child : NULL; p; p = p->next_sibling) {
        if (p == child) return 1;
    }
    return 0;
}

int eh_node_walk(eh_node_t *root, eh_node_visit_fn callback, void *user_data) {
    eh_node_t *child;
    if (!root || !callback) return 0;
    if (callback(root, 0, user_data)) return 1;
    for (child = root->first_child; child; child = child->next_sibling) {
        /* A child traversal is done recursively through an explicit helper
           to keep the reported depth correct. */
        eh_node_t *stack_nodes[256];
        size_t stack_depths[256];
        size_t top = 0;
        stack_nodes[top] = child;
        stack_depths[top++] = 1;
        while (top) {
            eh_node_t *current = stack_nodes[--top];
            size_t depth = stack_depths[top];
            eh_node_t *next;
            if (callback(current, depth, user_data)) return 1;
            for (next = current->last_child; next; next = next->previous_sibling) {
                if (top < 256) {
                    stack_nodes[top] = next;
                    stack_depths[top++] = depth + 1;
                }
            }
        }
    }
    return 0;
}

eh_node_t *eh_node_parent(const eh_node_t *n) { return n ? n->parent : NULL; }
eh_node_t *eh_node_first_child(const eh_node_t *n) { return n ? n->first_child : NULL; }
eh_node_t *eh_node_last_child(const eh_node_t *n) { return n ? n->last_child : NULL; }
eh_node_t *eh_node_next_sibling(const eh_node_t *n) { return n ? n->next_sibling : NULL; }
eh_node_t *eh_node_previous_sibling(const eh_node_t *n) { return n ? n->previous_sibling : NULL; }

int eh_node_insert_before(eh_node_t *parent, eh_node_t *reference, eh_node_t *child) {
    if (!parent || !reference || !child || child == parent) return 0;
    if (!is_child_of(parent, reference) || child->parent || child->previous_sibling ||
        child->next_sibling || is_ancestor(child, parent)) return 0;
    child->parent = parent;
    child->previous_sibling = reference->previous_sibling;
    child->next_sibling = reference;
    if (reference->previous_sibling) reference->previous_sibling->next_sibling = child;
    else parent->first_child = child;
    reference->previous_sibling = child;
    return 1;
}

int eh_node_insert_after(eh_node_t *parent, eh_node_t *reference, eh_node_t *child) {
    if (!parent || !reference || !child || child == parent) return 0;
    if (!is_child_of(parent, reference) || child->parent || child->previous_sibling ||
        child->next_sibling || is_ancestor(child, parent)) return 0;
    child->parent = parent;
    child->next_sibling = reference->next_sibling;
    child->previous_sibling = reference;
    if (reference->next_sibling) reference->next_sibling->previous_sibling = child;
    else parent->last_child = child;
    reference->next_sibling = child;
    return 1;
}

int eh_node_replace_child(eh_node_t *parent, eh_node_t *old_child, eh_node_t *new_child) {
    if (!parent || !old_child || !new_child || old_child == new_child) return 0;
    if (!is_child_of(parent, old_child) || new_child->parent || new_child->previous_sibling ||
        new_child->next_sibling || is_ancestor(new_child, parent)) return 0;
    new_child->parent = parent;
    new_child->previous_sibling = old_child->previous_sibling;
    new_child->next_sibling = old_child->next_sibling;
    if (old_child->previous_sibling) old_child->previous_sibling->next_sibling = new_child;
    else parent->first_child = new_child;
    if (old_child->next_sibling) old_child->next_sibling->previous_sibling = new_child;
    else parent->last_child = new_child;
    old_child->parent = NULL;
    old_child->previous_sibling = NULL;
    old_child->next_sibling = NULL;
    return 1;
}
