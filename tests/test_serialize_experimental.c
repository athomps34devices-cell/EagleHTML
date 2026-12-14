#include "eaglehtml/serialize_experimental.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

static void check(int condition, const char *name) {
    if (condition) printf("[PASS] %s\n", name);
    else { printf("[FAIL] %s\n", name); ++failures; }
}

static void check_html(eh_node_t *node, const char *expected, const char *name) {
    char *actual = eh_node_to_html_experimental(node);
    check(actual && strcmp(actual, expected) == 0, name);
    free(actual);
}

int main(void) {
    eh_node_t *doc = eh_node_create(EH_NODE_DOCUMENT, NULL);
    eh_node_t *div = eh_node_create(EH_NODE_ELEMENT, "div");
    eh_node_t *text = eh_node_create(EH_NODE_TEXT, NULL);
    eh_node_t *br = eh_node_create(EH_NODE_ELEMENT, "br");
    eh_node_t *script = eh_node_create(EH_NODE_ELEMENT, "script");
    eh_node_t *script_text = eh_node_create(EH_NODE_TEXT, NULL);
    eh_node_t *style = eh_node_create(EH_NODE_ELEMENT, "style");
    eh_node_t *style_text = eh_node_create(EH_NODE_TEXT, NULL);
    eh_node_t *comment = eh_node_create(EH_NODE_COMMENT, NULL);
    eh_node_t *empty = eh_node_create(EH_NODE_ELEMENT, "empty");

    if (!doc || !div || !text || !br || !script || !script_text || !style ||
        !style_text || !comment || !empty)
        return 2;

    eh_node_set_attribute(div, "title", "A & \"B\" <C>");
    eh_node_set_text(text, "Tom & Jerry <3 > 2");
    eh_node_append_child(div, text);
    eh_node_append_child(doc, div);
    eh_node_append_child(doc, br);
    check_html(doc,
        "<div title=\"A &amp; &quot;B&quot; &lt;C&gt;\">Tom &amp; Jerry &lt;3 &gt; 2</div><br>",
        "text and attribute escaping");

    eh_node_set_text(script_text, "if (a < b && c > d) x = \"ok\";");
    eh_node_append_child(script, script_text);
    eh_node_set_text(style_text, "a > b { content: \"<x>\"; }");
    eh_node_append_child(style, style_text);
    check_html(script, "<script>if (a < b && c > d) x = \"ok\";</script>",
        "script raw text");
    check_html(style, "<style>a > b { content: \"<x>\"; }</style>",
        "style raw text");

    eh_node_set_text(comment, "ends-with-dash-");
    check_html(comment, "<!--ends-with-dash- -->", "comment trailing dash");
    eh_node_set_text(comment, "a--b");
    check_html(comment, "<!--a- -b-->", "comment double-dash sanitation");

    check_html(br, "<br>", "void element");
    check_html(empty, "<empty></empty>", "empty element");
    check_html(NULL, "", "NULL node");

    eh_node_destroy(doc);
    eh_node_destroy(br);
    eh_node_destroy(script);
    eh_node_destroy(style);
    eh_node_destroy(comment);
    eh_node_destroy(empty);

    printf("\nFailures: %d\n", failures);
    return failures ? 1 : 0;
}
