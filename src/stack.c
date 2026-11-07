#include <cutil.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static inline size_t stack_len(void *st) {
    return st ? ((StackHeader *)st - 1)->count : 0;
}

static inline size_t stack_capacity(void *st) {
    return st ? ((StackHeader *)st - 1)->capacity : 0;
}

static inline bool stack_is_empty(void *st) { return cutil_stack_len(st) == 0; }

static inline void stack_free(void *st) {
    if (st) {
        free(((StackHeader *)st) - 1);
        st = NULL;
    }
}

const cutil_stack_namespace stack = {
    .capacity = stack_capacity,
    .free = stack_free,
    .is_empty = stack_is_empty,
    .len = stack_len,
};
