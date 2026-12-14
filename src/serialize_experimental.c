#include "eaglehtml/serialize_experimental.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct { char *data; size_t length, capacity; int failed; } builder_t;

static int reserve(builder_t *b, size_t extra) {
    size_t need, cap;
    char *p;
    if (b->failed || extra > SIZE_MAX - b->length - 1) return b->failed = 1, 0;
    need = b->length + extra + 1;
    if (need <= b->capacity) return 1;
    cap = b->capacity ? b->capacity : 128;
    while (cap < need) {
        if (cap > SIZE_MAX / 2) { cap = need; break; }
        cap *= 2;
    }
    p = (char *)realloc(b->data, cap);
    if (!p) return b->failed = 1, 0;
    b->data = p; b->capacity = cap;
    return 1;
}
static void append_n(builder_t *b, const char *s, size_t n) {
    if (!s || !reserve(b, n)) return;
    memcpy(b->data + b->length, s, n); b->length += n; b->data[b->length] = 0;
}
static void append(builder_t *b, const char *s) { if (s) append_n(b, s, strlen(s)); }
static int is_void(const char *s) {
    static const char *const names[] = {"area","base","br","col","embed","hr","img","input",
        "link","meta","param","source","track","wbr"};
    size_t i;
    for (i=0;i<sizeof names/sizeof names[0];++i) if (s && strcmp(s,names[i])==0) return 1;
    return 0;
}
static void escaped(builder_t *b, const char *s, int attr) {
    const unsigned char *p = (const unsigned char *)(s ? s : "");
    for (; *p; ++p) {
        switch (*p) {
        case '&': append(b,"&amp;"); break;
        case '<': append(b,"&lt;"); break;
        case '>': append(b,"&gt;"); break;
        case '"': if (attr) append(b,"&quot;"); else append_n(b,(const char *)p,1); break;
        default: append_n(b,(const char *)p,1); break;
        }
    }
}
static void serialize(builder_t *b, const eh_node_t *n) {
    const eh_attribute_t *a;
    const eh_node_t *c;
    if (!n || b->failed) return;
    switch (n->type) {
    case EH_NODE_DOCUMENT:
        for (c=n->first_child;c;c=c->next_sibling) serialize(b,c);
        break;
    case EH_NODE_DOCTYPE:
        append(b,"<!DOCTYPE "); append(b,n->name ? n->name : "html"); append(b,">");
        break;
    case EH_NODE_COMMENT: {
        const char *p = n->text ? n->text : "";
        append(b,"<!--");
        {
            size_t length = strlen(p);
            while (*p) {
                if (p[0]=='-' && p[1]=='-') { append(b,"- -"); p+=2; }
                else { append_n(b,p,1); ++p; }
            }
            if (length && p[-1] == '-') append(b," ");
        }
        append(b,"-->");
        break;
    }
    case EH_NODE_TEXT:
        if (n->parent && n->parent->type == EH_NODE_ELEMENT && n->parent->name &&
            (strcmp(n->parent->name,"script")==0 || strcmp(n->parent->name,"style")==0))
            append(b,n->text ? n->text : "");
        else escaped(b,n->text,0);
        break;
    case EH_NODE_ELEMENT:
        append(b,"<"); append(b,n->name ? n->name : "");
        for (a=n->attributes;a;a=a->next) {
            append(b," "); append(b,a->name ? a->name : ""); append(b,"=\"");
            escaped(b,a->value,1); append(b,"\"");
        }
        append(b,">");
        if (!is_void(n->name)) {
            for (c=n->first_child;c;c=c->next_sibling) serialize(b,c);
            append(b,"</"); append(b,n->name ? n->name : ""); append(b,">");
        }
        break;
    }
}
char *eh_node_to_html_experimental(const eh_node_t *node) {
    builder_t b = {0};
    serialize(&b,node);
    if (b.failed) { free(b.data); return NULL; }
    if (!b.data) {
        b.data = (char *)malloc(1);
        if (!b.data) return NULL;
        b.data[0] = 0;
    }
    return b.data;
}
