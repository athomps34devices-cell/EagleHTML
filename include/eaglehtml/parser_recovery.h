#ifndef EAGLEHTML_PARSER_RECOVERY_H
#define EAGLEHTML_PARSER_RECOVERY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* HTML tree-construction helpers for optional parser recovery integration. */
int eh_parser_should_close_open_element(const char *open_name, const char *incoming_name);
size_t eh_parser_find_raw_text_end(const char *input, size_t length,
                                   size_t start, const char *tag_name);

#ifdef __cplusplus
}
#endif
#endif
