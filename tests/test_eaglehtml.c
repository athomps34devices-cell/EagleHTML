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

static void test_serialization(void) {
    eh_node_t *document = eh_node_create(EH_NODE_DOCUMENT, NULL);
    eh_node_t *doctype = eh_node_create(EH_NODE_DOCTYPE, "html");
    eh_node_t *html = eh_node_create(EH_NODE_ELEMENT, "html");
    eh_node_t *body = eh_node_create(EH_NODE_ELEMENT, "body");
    eh_node_t *div = eh_node_create(EH_NODE_ELEMENT, "div");
    eh_node_t *text = eh_node_create(EH_NODE_TEXT, NULL);
    eh_node_t *comment = eh_node_create(EH_NODE_COMMENT, NULL);
    eh_node_t *br = eh_node_create(EH_NODE_ELEMENT, "br");

    check(
        document && doctype && html && body &&
        div && text && comment && br,
        "Serialization node creation"
    );

    if (!document || !doctype || !html || !body ||
        !div || !text || !comment || !br) {
        eh_node_destroy(document);
        eh_node_destroy(doctype);
        eh_node_destroy(html);
        eh_node_destroy(body);
        eh_node_destroy(div);
        eh_node_destroy(text);
        eh_node_destroy(comment);
        eh_node_destroy(br);
        return;
    }

    eh_node_set_attribute(html, "lang", "en");
    eh_node_set_attribute(div, "id", "main");
    eh_node_set_attribute(div, "title", "A & \"B\"");

    eh_node_set_text(text, "Hello & <world>");
    eh_node_set_text(comment, " Test comment ");

    eh_node_append_child(document, doctype);
    eh_node_append_child(document, html);
    eh_node_append_child(html, body);
    eh_node_append_child(body, div);
    eh_node_append_child(div, text);
    eh_node_append_child(body, br);
    eh_node_append_child(body, comment);

    char *serialized = eh_node_to_html(document);

    check(serialized != NULL, "HTML serialization");

    check(
        serialized &&
        strcmp(
            serialized,
            "<!DOCTYPE html>"
            "<html lang=\"en\">"
            "<body>"
            "<div title=\"A &amp; &quot;B&quot;\" id=\"main\">"
            "Hello &amp; &lt;world&gt;"
            "</div>"
            "<br>"
            "<!-- Test comment -->"
            "</body>"
            "</html>"
        ) == 0,
        "Correct serialized HTML"
    );

    free(serialized);
    eh_node_destroy(document);

    check(
        eh_node_to_html(NULL) == NULL,
        "NULL serialization handling"
    );
}

static void test_cloning(void) {
    eh_node_t *root = eh_node_create(EH_NODE_ELEMENT, "div");
    eh_node_t *child = eh_node_create(EH_NODE_ELEMENT, "p");
    eh_node_t *text = eh_node_create(EH_NODE_TEXT, NULL);

    check(
        root && child && text,
        "Clone test node creation"
    );

    if (!root || !child || !text) {
        eh_node_destroy(root);
        eh_node_destroy(child);
        eh_node_destroy(text);
        return;
    }

    eh_node_set_attribute(root, "id", "original");
    eh_node_set_attribute(child, "class", "message");
    eh_node_set_text(text, "Hello from EagleHTML");

    eh_node_append_child(root, child);
    eh_node_append_child(child, text);

    eh_node_t *clone = eh_node_clone(root);

    check(clone != NULL, "DOM cloning");

    check(
        clone && clone != root,
        "Clone is a separate node"
    );

    check(
        clone && clone->first_child &&
        strcmp(clone->first_child->name, "p") == 0,
        "Clone preserves child elements"
    );

    check(
        clone && clone->first_child &&
        clone->first_child->first_child &&
        strcmp(
            clone->first_child->first_child->text,
            "Hello from EagleHTML"
        ) == 0,
        "Clone preserves text content"
    );

    check(
        clone &&
        strcmp(
            eh_node_get_attribute(clone, "id"),
            "original"
        ) == 0,
        "Clone preserves attributes"
    );

    eh_node_set_attribute(root, "id", "changed");

    check(
        clone &&
        strcmp(
            eh_node_get_attribute(clone, "id"),
            "original"
        ) == 0,
        "Clone attributes are independent"
    );

    eh_node_destroy(root);
    eh_node_destroy(clone);

    check(
        eh_node_clone(NULL) == NULL,
        "NULL cloning handling"
    );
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
    test_serialization();
    test_cloning();

    printf("\nFailures: %d\n", failures);

    return failures ? 1 : 0;
}