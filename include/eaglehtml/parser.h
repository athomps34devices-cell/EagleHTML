#ifndef EAGLEHTML_PARSER_H
#define EAGLEHTML_PARSER_H

#include "node.h"

#include <stddef.h>

typedef struct {
    size_t error_count;
    size_t node_count;
} eh_parse_result_t;

eh_node_t *eh_parse(
    const char *html,
    size_t length,
    eh_parse_result_t *result
);

eh_node_t *eh_parse_string(
    const char *html,
    eh_parse_result_t *result
);

#endif