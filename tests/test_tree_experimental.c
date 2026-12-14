#include "eaglehtml/tree.h"
#include <stdio.h>

static int visited;
static int count_nodes(eh_node_t *node, size_t depth, void *data) {
    (void)node; (void)depth; (void)data; ++visited; return 0;
}

int main(void) {
    eh_node_t *root = eh_node_create(EH_NODE_ELEMENT, "root");
    eh_node_t *a = eh_node_create(EH_NODE_ELEMENT, "a");
    eh_node_t *b = eh_node_create(EH_NODE_ELEMENT, "b");
    eh_node_t *c = eh_node_create(EH_NODE_ELEMENT, "c");
    int failed = 0;
    if (!root || !a || !b || !c) return 2;
    if (eh_node_append_child(root,a) != 0 || eh_node_append_child(root,c) != 0) failed = 1;
    if (!eh_node_insert_before(root,c,b)) failed = 1;
    if (root->first_child != a || a->next_sibling != b || b->next_sibling != c) failed = 1;
    visited = 0;
    if (eh_node_walk(root,count_nodes,NULL) != 0 || visited != 4) failed = 1;
    if (!failed) puts("[PASS] experimental tree operations");
    else puts("[FAIL] experimental tree operations");
    eh_node_destroy(root);
    return failed ? 1 : 0;
}
