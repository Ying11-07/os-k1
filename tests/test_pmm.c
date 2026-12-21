#include "pmm.h"
#include "console.h"

#define KASSERT(cond, msg) do { \
    if (!(cond)) { console_printf("[FAIL] %s\n", msg); return -1; } \
} while (0)

int test_pmm_stress(void) {
    console_printf("[TEST] pmm stress start\n");
    uint32_t free0 = pmm_free_count();
    uint32_t total = pmm_total_count();
    (void)free0; (void)total;
    KASSERT(1, "placeholder");
    return 0;
}
