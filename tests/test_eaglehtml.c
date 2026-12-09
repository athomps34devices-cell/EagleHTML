#include <eaglehtml/eaglehtml.h>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int failures = 0;

static void check(int condition, const char *name) {
    if (condition) {
        printf("[PASS] %s\n", name);
    } else {
        printf("[FAIL] %s\n", name);
        failures++;
    }
}

static void test_dom_queries(void) {
    eh_parse_result_t result;

    eh_node_t *document = eh_parse_string(
        "<html><body>"
        "<div id=\"main\" class=\"container primary\">"
        "<p class=\"text\">Hello <b>world</b>!</p>"
        "<p class=\"text\">Second paragraph</p>"
        "</div>"
        "</body></html>",
        &result
    );

    check(document != NULL, "DOM query document parsing");

    if (!document) {
        return;
    }

    eh_node_t *main_node =
        eh_node_get_element_by_id(document, "main");

    check(main_node != NULL, "Element lookup by ID");

    check(
        main_node && strcmp(main_node->name, "div") == 0,
        "Correct ID lookup result"
    );

    eh_node_t *paragraphs[4];

    size_t paragraph_count = eh_node_get_elements_by_tag_name(
        document,
        "p",
        paragraphs,
        4
    );

    check(paragraph_count == 2, "Elements lookup by tag name");

    eh_node_t *text_nodes[4];

    size_t text_count = eh_node_get_elements_by_class_name(
        document,
        "text",
        text_nodes,
        4
    );

    check(text_count == 2, "Elements lookup by class name");

    char *text = eh_node_get_text_content(main_node);

    check(text != NULL, "Text content extraction");

    check(
        text && strcmp(text, "Hello world!Second paragraph") == 0,
        "Correct text content"
    );

    free(text);
    eh_node_destroy(document);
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
        html_node &&
        strcmp(eh_node_get_attribute(html_node, "LANG"), "en") == 0,
        "Case-insensitive attribute lookup"
    );

    check(
        heading &&
        strcmp(eh_node_get_attribute(heading, "id"), "title") == 0,
        "Attribute lookup"
    );

    check(
        heading &&
        heading->first_child &&
        strcmp(heading->first_child->text, "Hello & welcome") == 0,
        "HTML entity decoding"
    );

    check(
        paragraph &&
        paragraph->first_child &&
        strcmp(
            paragraph->first_child->text,
            "EagleOS is running."
        ) == 0,
        "Text content"
    );

    check(result.node_count >= 10, "Node counting");

    eh_node_destroy(document);

    eh_node_t *malformed = eh_parse_string(
        "<div><p>Hello</div>",
        &result
    );

    check(malformed != NULL, "Malformed HTML recovery");

    eh_node_destroy(malformed);

    test_dom_queries();

    printf("\nFailures: %d\n", failures);

    return failures ? 1 : 0;
}