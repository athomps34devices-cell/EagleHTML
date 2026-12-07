#include <eaglehtml/eaglehtml.h>

#include <stdio.h>
#include <string.h>

static int failures = 0;

static void check(int condition, const char *name) {
    if (condition) {
        printf("[PASS] %s\n", name);
    } else {
        printf("[FAIL] %s\n", name);
        failures++;
    }
}

int main(void) {
    const char *html =
        "<!DOCTYPE html>"
        "<html lang=\"en\">"
        "<head><title>EagleHTML</title></head>"
        "<body>"
        "<h1 id=\"title\">Hello &amp; welcome</h1>"
        "<p class='message'>EagleOS is running.</p>"
        "<br>"
        "<!-- Test comment -->"
        "</body>"
        "</html>";

    eh_parse_result_t result;

    eh_node_t *document = eh_parse_string(html, &result);

    check(document != NULL, "Document parsing");

    if (!document) {
        return 1;
    }

    check(
        document->type == EH_NODE_DOCUMENT,
        "Document node"
    );

    eh_node_t *html_node = eh_node_find_first(document, "html");

    check(html_node != NULL, "HTML element");

    eh_node_t *head = eh_node_find_first(document, "head");
    eh_node_t *body = eh_node_find_first(document, "body");
    eh_node_t *title = eh_node_find_first(document, "title");
    eh_node_t *heading = eh_node_find_first(document, "h1");
    eh_node_t *paragraph = eh_node_find_first(document, "p");

    check(head != NULL, "Head element");
    check(body != NULL, "Body element");
    check(title != NULL, "Title element");
    check(heading != NULL, "Heading element");
    check(paragraph != NULL, "Paragraph element");

    check(
        strcmp(eh_node_get_attribute(html_node, "LANG"), "en") == 0,
        "Case-insensitive attribute lookup"
    );

    check(
        strcmp(eh_node_get_attribute(heading, "id"), "title") == 0,
        "Attribute lookup"
    );

    check(
        heading->first_child != NULL &&
        strcmp(heading->first_child->text, "Hello & welcome") == 0,
        "HTML entity decoding"
    );

    check(
        paragraph->first_child != NULL &&
        strcmp(
            paragraph->first_child->text,
            "EagleOS is running."
        ) == 0,
        "Text content"
    );

    check(
        result.node_count >= 10,
        "Node counting"
    );

    eh_node_destroy(document);

    eh_node_t *malformed = eh_parse_string(
        "<div><p>Hello</div>",
        &result
    );

    check(
        malformed != NULL,
        "Malformed HTML recovery"
    );

    eh_node_destroy(malformed);

    printf("\nFailures: %d\n", failures);

    return failures ? 1 : 0;
}