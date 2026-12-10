#ifndef EAGLEHTML_H
#define EAGLEHTML_H

#include "node.h"
#include "parser.h"
#include "tokenizer.h"
#include "dom.h"
#include "serialize.h"

#define EAGLEHTML_VERSION_MAJOR 1
#define EAGLEHTML_VERSION_MINOR 0
#define EAGLEHTML_VERSION_PATCH 0

#define EAGLEHTML_VERSION "1.0.0"

typedef void *(*eh_allocate_fn)(size_t size);
typedef void (*eh_deallocate_fn)(void *pointer);

typedef struct {
    eh_allocate_fn allocate;
    eh_deallocate_fn deallocate;
} eh_allocator_t;

int eh_set_allocator(const eh_allocator_t *allocator);
void eh_reset_allocator(void);

#endif