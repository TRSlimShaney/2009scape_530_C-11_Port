// memcpy, memmove and memset for the console, in place of its C library's, which take 4 bytes at a time at most, and single ones
// if the places are not alike. The processor can take 16. wrongCopies in main.cpp compares them with plain loops.
#ifdef _EE

#include <cstddef>
#include <cstdint>

#pragma GCC optimize("no-tree-loop-distribute-patterns")  // or the loops here would become calls of these functions

namespace {

typedef uint32_t __attribute__((may_alias)) Word;
typedef uint64_t __attribute__((may_alias)) Eight;
struct __attribute__((packed, may_alias)) Anywhere {
    uint64_t eight;
};

// In this order, which is right also if "to" is before "from" and they overlap: what is read together is read before it is written.
void copyForward(uint8_t* to, const uint8_t* from, size_t count) {
    const uintptr_t apart = reinterpret_cast<uintptr_t>(to) ^ reinterpret_cast<uintptr_t>(from);
    if (count >= 16) {
        while ((reinterpret_cast<uintptr_t>(to) & 7) != 0) {
            *to++ = *from++;
            count--;
        }
        if ((apart & 7) != 0) {
            for (; count >= 16; count -= 16, to += 16, from += 16) {
                const uint64_t a = reinterpret_cast<const Anywhere*>(from)->eight, b = reinterpret_cast<const Anywhere*>(from + 8)->eight;
                reinterpret_cast<Eight*>(to)[0] = a;
                reinterpret_cast<Eight*>(to)[1] = b;
            }
        } else {
            if ((apart & 8) == 0) {
                if ((reinterpret_cast<uintptr_t>(to) & 8) != 0 && count >= 8) {
                    *reinterpret_cast<Eight*>(to) = *reinterpret_cast<const Eight*>(from);
                    to += 8;
                    from += 8;
                    count -= 8;
                }
                for (; count >= 64; count -= 64, to += 64, from += 64) {
                    __asm__ volatile(
                        "lq $8, 0(%1)\n\tlq $9, 16(%1)\n\tlq $10, 32(%1)\n\tlq $11, 48(%1)\n\t"
                        "sq $8, 0(%0)\n\tsq $9, 16(%0)\n\tsq $10, 32(%0)\n\tsq $11, 48(%0)" : : "r"(to), "r"(from) : "$8", "$9", "$10", "$11", "memory");
                }
            }
            for (; count >= 32; count -= 32, to += 32, from += 32) {
                Eight* const target = reinterpret_cast<Eight*>(to);
                const Eight* const source = reinterpret_cast<const Eight*>(from);
                const uint64_t a = source[0], b = source[1], c = source[2], d = source[3];
                target[0] = a;
                target[1] = b;
                target[2] = c;
                target[3] = d;
            }
            for (; count >= 8; count -= 8, to += 8, from += 8) *reinterpret_cast<Eight*>(to) = *reinterpret_cast<const Eight*>(from);
        }
    }
    if (((reinterpret_cast<uintptr_t>(to) | reinterpret_cast<uintptr_t>(from)) & 3) == 0) {
        for (; count >= 4; count -= 4, to += 4, from += 4) *reinterpret_cast<Word*>(to) = *reinterpret_cast<const Word*>(from);
    }
    for (; count != 0; count--) *to++ = *from++;
}

// From the end, for a "to" in the middle of what is copied
void copyBackward(uint8_t* to, const uint8_t* from, size_t count) {
    to += count;
    from += count;
    if (((reinterpret_cast<uintptr_t>(to) ^ reinterpret_cast<uintptr_t>(from)) & 7) == 0) {
        for (; count != 0 && (reinterpret_cast<uintptr_t>(to) & 7) != 0; count--) *--to = *--from;
        for (; count >= 8; count -= 8) {
            to -= 8;
            from -= 8;
            *reinterpret_cast<Eight*>(to) = *reinterpret_cast<const Eight*>(from);
        }
    }
    for (; count != 0; count--) *--to = *--from;
}

} // namespace

extern "C" void* memcpy(void* to, const void* from, size_t count) {
    copyForward(static_cast<uint8_t*>(to), static_cast<const uint8_t*>(from), count);
    return to;
}

extern "C" void* memmove(void* to, const void* from, size_t count) {
    if (reinterpret_cast<uintptr_t>(to) - reinterpret_cast<uintptr_t>(from) >= count) copyForward(static_cast<uint8_t*>(to), static_cast<const uint8_t*>(from), count);
    else copyBackward(static_cast<uint8_t*>(to), static_cast<const uint8_t*>(from), count);
    return to;
}

extern "C" void* memset(void* to, int value, size_t count) {
    uint8_t* at = static_cast<uint8_t*>(to);
    if (count >= 16) {
        const uint64_t eight = (uint64_t)(value & 0xFF) * 0x0101010101010101u;
        for (; (reinterpret_cast<uintptr_t>(at) & 7) != 0; count--) *at++ = (uint8_t)value;
        if ((reinterpret_cast<uintptr_t>(at) & 8) != 0 && count >= 8) {
            *reinterpret_cast<Eight*>(at) = eight;
            at += 8;
            count -= 8;
        }
        for (; count >= 64; count -= 64, at += 64) {
            __asm__ volatile("pcpyld $8, %1, %1\n\tsq $8, 0(%0)\n\tsq $8, 16(%0)\n\tsq $8, 32(%0)\n\tsq $8, 48(%0)" : : "r"(at), "r"(eight) : "$8", "memory");
        }
        for (; count >= 8; count -= 8, at += 8) *reinterpret_cast<Eight*>(at) = eight;
    }
    for (; count != 0; count--) *at++ = (uint8_t)value;
    return to;
}

// ---- the heap's lock -----------------------------------------------------------------------

// The C library's asks the system three times for each block that is taken or given back. This one only does so when two threads
// want the heap at once. That is enough here: a thread is only interrupted by more important ones, which go on until they have to
// wait, and never have to while they have the lock. So whoever finds it open can take it, even if others had it in between.

#include <kernel.h>

namespace {

volatile uintptr_t s_holder = 0;  // where the stack of the thread that has it was, or 0
volatile int s_depth = 0, s_waiting = 0;
volatile int s_opened = -1;  // a semaphore

int newSemaphore() {
    ee_sema_t wanted = {};
    wanted.max_count = 16;
    return CreateSema(&wanted);
}

} // namespace

extern "C" {

struct _reent;

void __malloc_lock(struct _reent*) {
    const uintptr_t here = reinterpret_cast<uintptr_t>(__builtin_frame_address(0));
    while (s_holder != 0) {
        const intptr_t apart = (intptr_t)(here - s_holder);
        if (apart > -1024 && apart < 1024) {  // the same thread: realloc calls malloc
            s_depth = s_depth + 1;
            return;
        }
        if (s_opened < 0) s_opened = newSemaphore();
        s_waiting = s_waiting + 1;
        WaitSema(s_opened);
    }
    s_holder = here;
    s_depth = 1;
}

void __malloc_unlock(struct _reent*) {
    s_depth = s_depth - 1;
    if (s_depth != 0) return;
    s_holder = 0;
    if (s_waiting == 0) return;
    s_waiting = s_waiting - 1;
    SignalSema(s_opened);
}

} // extern "C"

#endif
