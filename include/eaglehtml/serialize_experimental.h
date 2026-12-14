#ifndef EAGLEHTML_SERIALIZE_EXPERIMENTAL_H
#define EAGLEHTML_SERIALIZE_EXPERIMENTAL_H

#include "node.h"

/* Experimental serializer variant. Returns a malloc-allocated HTML string. */
char *eh_node_to_html_experimental(const eh_node_t *node);

#endif
