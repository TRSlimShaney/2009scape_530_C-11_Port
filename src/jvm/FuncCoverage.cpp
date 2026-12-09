// Function coverage for the oracle tests (CMake option RT4_FUNC_COVERAGE): the game library is
// compiled with -finstrument-functions, so every function entered calls __cyg_profile_func_enter.
// The hooks record each function's address once (a lock-free open-addressed table), and at exit,
// when the environment variable RT4_FUNC_COVERAGE names a file, append to it one line per rt4::
// function in the executable: "hit <name>" for the ones that ran, "all <name>" for every one.
// Tests that leave with std::_Exit call jvm::runBeforeQuickExit first.
// tools/func-coverage.py merges those files into a ran/total count per class.
// This file is compiled without the instrumentation (its own calls would recurse).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>

#include "jvm/QuickExit.h"

#if defined(_WIN32)
#include <windows.h>
#include <dbghelp.h>
#endif

namespace {

const size_t kSlots = size_t(1) << 20;  // more than the number of functions in the port
std::atomic<uintptr_t>* table() {
    static std::atomic<uintptr_t>* t = new std::atomic<uintptr_t>[kSlots]();
    return t;
}

void record(uintptr_t fn) {
    std::atomic<uintptr_t>* t = table();
    size_t i = (size_t)((fn >> 4) * 0x9E3779B97F4A7C15ULL) & (kSlots - 1);
    for (;;) {
        uintptr_t v = t[i].load(std::memory_order_relaxed);
        if (v == fn) return;
        if (v == 0) {
            if (t[i].compare_exchange_strong(v, fn)) return;
            if (v == fn) return;
        }
        i = (i + 1) & (kSlots - 1);
    }
}

#if defined(_WIN32)
std::set<std::string>* allNames;

BOOL CALLBACK collect(PSYMBOL_INFO sym, ULONG, PVOID) {
    if (sym->Tag == 5 /* SymTagFunction */ && std::strncmp(sym->Name, "rt4::", 5) == 0) allNames->insert(sym->Name);
    return TRUE;
}
#endif

void report() {
    static bool done = false;  // atexit, or jvm::runBeforeQuickExit before std::_Exit
    if (done) return;
    done = true;
    const char* path = std::getenv("RT4_FUNC_COVERAGE");
    if (!path || !*path) return;
    std::FILE* out = std::fopen(path, "a");
    if (!out) return;
#if defined(_WIN32)
    HANDLE proc = GetCurrentProcess();
    char dir[MAX_PATH];
    GetModuleFileNameA(nullptr, dir, MAX_PATH);
    char* slash = std::strrchr(dir, '\\');
    if (slash) *slash = 0;
    SymSetOptions(SYMOPT_UNDNAME);
    SymInitialize(proc, dir, TRUE);
    std::set<std::string> hit, all;
    char buf[sizeof(SYMBOL_INFO) + 1024];
    SYMBOL_INFO* sym = reinterpret_cast<SYMBOL_INFO*>(buf);
    std::atomic<uintptr_t>* t = table();
    for (size_t i = 0; i < kSlots; i++) {
        uintptr_t fn = t[i].load();
        if (!fn) continue;
        sym->SizeOfStruct = sizeof(SYMBOL_INFO);
        sym->MaxNameLen = 1023;
        DWORD64 disp = 0;
        if (SymFromAddr(proc, (DWORD64)fn, &disp, sym) && std::strncmp(sym->Name, "rt4::", 5) == 0) hit.insert(sym->Name);
    }
    allNames = &all;
    SymEnumSymbols(proc, (ULONG64)GetModuleHandleA(nullptr), "*", collect, nullptr);
    for (const std::string& n : hit) std::fprintf(out, "hit %s\n", n.c_str());
    for (const std::string& n : all) std::fprintf(out, "all %s\n", n.c_str());
#endif
    std::fclose(out);
}

struct Reporter {
    Reporter() {
        table();
        std::atexit(report);
        jvm::beforeQuickExit = report;
    }
} reporter;

}  // namespace

extern "C" {
void __cyg_profile_func_enter(void* fn, void*) { record((uintptr_t)fn); }
void __cyg_profile_func_exit(void*, void*) {}
}
