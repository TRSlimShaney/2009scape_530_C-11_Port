// What the compiler's checks for overflow call in a build with RT4_FIND_OVERFLOWS (see CMakeLists.txt).
// Each place in the code is reported once: to stderr, and to the file that RT4_OVERFLOW_LOG names.
#ifdef RT4_FIND_OVERFLOWS

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <set>
#include <string>

namespace {

struct Place {
    const char* file;
    uint32_t line, column;
};

void report(Place& place, const char* what, long long a, long long b) {
    static std::mutex mutex;
    static std::set<std::string> known;
    std::lock_guard<std::mutex> lock(mutex);
    const std::string at = std::string(place.file) + ":" + std::to_string(place.line) + ":" + std::to_string(place.column) + ": " + what;
    if (!known.insert(at).second) return;
    std::fprintf(stderr, "overflow: %s (%lld, %lld)\n", at.c_str(), a, b);
    const char* const log = std::getenv("RT4_OVERFLOW_LOG");
    if (log == nullptr) return;
    if (std::FILE* const out = std::fopen(log, "a")) {
        std::fprintf(out, "%s (%lld, %lld)\n", at.c_str(), a, b);
        std::fclose(out);
    }
}

} // namespace

// The names and what they are given are the compiler's. Numbers of up to 64 bits come as they are.
extern "C" {
void __ubsan_handle_add_overflow(Place* place, intptr_t a, intptr_t b) { report(*place, "+", a, b); }
void __ubsan_handle_sub_overflow(Place* place, intptr_t a, intptr_t b) { report(*place, "-", a, b); }
void __ubsan_handle_mul_overflow(Place* place, intptr_t a, intptr_t b) { report(*place, "*", a, b); }
void __ubsan_handle_negate_overflow(Place* place, intptr_t a) { report(*place, "negated", a, 0); }
void __ubsan_handle_divrem_overflow(Place* place, intptr_t a, intptr_t b) { report(*place, "/", a, b); }
void __ubsan_handle_shift_out_of_bounds(Place* place, intptr_t a, intptr_t b) { report(*place, "shift", a, b); }
void __ubsan_handle_float_cast_overflow(Place* place, intptr_t) { report(*place, "fraction to whole", 0, 0); }
}

#endif
