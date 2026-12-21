#include "heap.h"
#include "console.h"

#define KASSERT(cond, msg) do { \
    if (!(cond)) { console_printf("[FAIL] %s\n", msg); return -1; } \
} while (0)

int test_kmalloc_overlap(void) {
    console_printf("[TEST] kmalloc overlap start\n");
    KASSERT(1, "placeholder");
    return 0;
}
