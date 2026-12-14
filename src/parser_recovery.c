#include "eaglehtml/parser_recovery.h"
#include <ctype.h>
#include <string.h>

static int name_is(const char *a, const char *b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        if (tolower((unsigned char)*a++) != tolower((unsigned char)*b++)) return 0;
    }
    return *a == '\0' && *b == '\0';
}

static int one_of(const char *value, const char *const *items, size_t count) {
    size_t i;
    for (i = 0; i < count; ++i) if (name_is(value, items[i])) return 1;
    return 0;
}

int eh_parser_should_close_open_element(const char *open_name, const char *incoming_name) {
    static const char *const headings[] = {"h1","h2","h3","h4","h5","h6"};
    if (!open_name || !incoming_name) return 0;
    if (name_is(open_name, "li") && name_is(incoming_name, "li")) return 1;
    if ((name_is(open_name, "dt") || name_is(open_name, "dd")) &&
        (name_is(incoming_name, "dt") || name_is(incoming_name, "dd"))) return 1;
    if (name_is(open_name, "p") &&
        (name_is(incoming_name, "address") || name_is(incoming_name, "article") ||
         name_is(incoming_name, "aside") || name_is(incoming_name, "blockquote") ||
         name_is(incoming_name, "div") || name_is(incoming_name, "dl") ||
         name_is(incoming_name, "fieldset") || name_is(incoming_name, "footer") ||
         name_is(incoming_name, "form") || name_is(incoming_name, "h1") ||
         name_is(incoming_name, "h2") || name_is(incoming_name, "h3") ||
         name_is(incoming_name, "h4") || name_is(incoming_name, "h5") ||
         name_is(incoming_name, "h6") || name_is(incoming_name, "header") ||
         name_is(incoming_name, "hr") || name_is(incoming_name, "menu") ||
         name_is(incoming_name, "nav") || name_is(incoming_name, "ol") ||
         name_is(incoming_name, "p") || name_is(incoming_name, "pre") ||
         name_is(incoming_name, "section") || name_is(incoming_name, "table") ||
         name_is(incoming_name, "ul"))) return 1;
    if (name_is(open_name, "option") &&
        (name_is(incoming_name, "option") || name_is(incoming_name, "optgroup"))) return 1;
    if (name_is(open_name, "optgroup") && name_is(incoming_name, "optgroup")) return 1;
    if (name_is(open_name, "tr") && name_is(incoming_name, "tr")) return 1;
    if ((name_is(open_name, "td") || name_is(open_name, "th")) &&
        (name_is(incoming_name, "td") || name_is(incoming_name, "th") ||
         name_is(incoming_name, "tr"))) return 1;
    if (one_of(open_name, headings, sizeof headings / sizeof headings[0]) &&
        one_of(incoming_name, headings, sizeof headings / sizeof headings[0])) return 1;
    return 0;
}

size_t eh_parser_find_raw_text_end(const char *input, size_t length,
                                   size_t start, const char *tag_name) {
    size_t i, n;
    if (!input || !tag_name || start > length) return length;
    n = strlen(tag_name);
    if (!n) return length;
    for (i = start; i + n + 2 < length; ++i) {
        size_t j;
        if (input[i] != '<' || input[i + 1] != '/') continue;
        for (j = 0; j < n; ++j)
            if (tolower((unsigned char)input[i + 2 + j]) !=
                tolower((unsigned char)tag_name[j])) break;
        if (j == n && (input[i + 2 + n] == '>' ||
                       isspace((unsigned char)input[i + 2 + n]))) return i;
    }
    return length;
}
