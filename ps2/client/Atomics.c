// The processor of a PlayStation 2 has nothing for these, and with one thread nothing is needed.
#include <stdint.h>

uint32_t fetchAdd(volatile void* at, uint32_t by, int order) __asm__("__atomic_fetch_add_4");
uint32_t fetchAdd(volatile void* at, uint32_t by, int order) {
    volatile uint32_t* const to = (volatile uint32_t*)at;
    const uint32_t before = *to;
    (void)order;
    *to = before + by;
    return before;
}
uint32_t fetchSub(volatile void* at, uint32_t by, int order) __asm__("__atomic_fetch_sub_4");
uint32_t fetchSub(volatile void* at, uint32_t by, int order) { return fetchAdd(at, -by, order); }
uint64_t fetchAdd8(volatile void* at, uint64_t by, int order) __asm__("__atomic_fetch_add_8");
uint64_t fetchAdd8(volatile void* at, uint64_t by, int order) {
    volatile uint64_t* const to = (volatile uint64_t*)at;
    const uint64_t before = *to;
    (void)order;
    *to = before + by;
    return before;
}
uint64_t fetchSub8(volatile void* at, uint64_t by, int order) __asm__("__atomic_fetch_sub_8");
uint64_t fetchSub8(volatile void* at, uint64_t by, int order) { return fetchAdd8(at, -by, order); }
uint8_t exchange1(volatile void* at, uint8_t value, int order) __asm__("__atomic_exchange_1");
uint8_t exchange1(volatile void* at, uint8_t value, int order) {
    volatile uint8_t* const to = (volatile uint8_t*)at;
    const uint8_t before = *to;
    (void)order;
    *to = value;
    return before;
}
uint64_t exchange8(volatile void* at, uint64_t value, int order) __asm__("__atomic_exchange_8");
uint64_t exchange8(volatile void* at, uint64_t value, int order) {
    volatile uint64_t* const to = (volatile uint64_t*)at;
    const uint64_t before = *to;
    (void)order;
    *to = value;
    return before;
}
_Bool compareExchange8(volatile void* at, void* expected, uint64_t value, int success, int failure) __asm__("__atomic_compare_exchange_8");
_Bool compareExchange8(volatile void* at, void* expected, uint64_t value, int success, int failure) {
    volatile uint64_t* const to = (volatile uint64_t*)at;
    uint64_t* const wanted = (uint64_t*)expected;
    (void)success;
    (void)failure;
    if (*to == *wanted) {
        *to = value;
        return 1;
    }
    *wanted = *to;
    return 0;
}

// The kit's own lock asks the system four times for each piece of memory; an interrupt must not ask for memory.
struct _reent;
void __malloc_lock(struct _reent* reent) { (void)reent; }
void __malloc_unlock(struct _reent* reent) { (void)reent; }
