#include <eaglehtml/eaglehtml.h>

#include <stdlib.h>

static eh_allocator_t current_allocator = {
    malloc,
    free
};

int eh_set_allocator(const eh_allocator_t *allocator) {
    if (!allocator || !allocator->allocate || !allocator->deallocate) {
        return -1;
    }

    current_allocator = *allocator;
    return 0;
}

void eh_reset_allocator(void) {
    current_allocator.allocate = malloc;
    current_allocator.deallocate = free;
}