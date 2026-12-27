#include "core/Errors.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <dbghelp.h>
#endif

namespace rt4 {

namespace {
std::atomic<int> s_missedChecks(0);
}

int missedChecks() { return s_missedChecks; }
void noteMissedCheck() { s_missedChecks++; }

Error::Error(const char* kind, const std::string& message)
    : message_(message), text_(message.empty() ? std::string(kind) : kind + (": " + message)) {
    traceError(text_);
}

void traceError(const std::string& what) {
    static const char* filter = std::getenv("RT4_TRACE");
    if (!filter || !*filter) return;
    if (!(filter[0] == '*' && filter[1] == 0) && what.find(filter) == std::string::npos) return;
    static std::mutex m;
    std::lock_guard<std::mutex> l(m);
    std::fprintf(stderr, "RT4_TRACE: %s\n", what.c_str());
#if defined(_WIN32)
    static bool init = false;
    HANDLE proc = GetCurrentProcess();
    if (!init) {
        char dir[MAX_PATH];
        GetModuleFileNameA(nullptr, dir, MAX_PATH);
        char* slash = std::strrchr(dir, '\\');
        if (slash) *slash = 0;
        SymSetOptions(SYMOPT_UNDNAME | SYMOPT_LOAD_LINES);
        SymInitialize(proc, dir, TRUE);
        init = true;
    }
    void* frames[48];
    USHORT n = CaptureStackBackTrace(2, 48, frames, nullptr);
    char buf[sizeof(SYMBOL_INFO) + 512];
    SYMBOL_INFO* sym = reinterpret_cast<SYMBOL_INFO*>(buf);
    for (USHORT i = 0; i < n; ++i) {
        sym->SizeOfStruct = sizeof(SYMBOL_INFO);
        sym->MaxNameLen = 511;
        DWORD64 disp = 0;
        if (SymFromAddr(proc, (DWORD64)frames[i], &disp, sym)) {
            IMAGEHLP_LINE64 line;
            line.SizeOfStruct = sizeof(line);
            DWORD ldisp = 0;
            if (SymGetLineFromAddr64(proc, (DWORD64)frames[i], &ldisp, &line))
                std::fprintf(stderr, "    at %s (%s:%lu)\n", sym->Name, line.FileName, (unsigned long)line.LineNumber);
            else
                std::fprintf(stderr, "    at %s+0x%llx\n", sym->Name, (unsigned long long)disp);
            continue;
        }
        HMODULE mod = nullptr;
        char name[MAX_PATH] = "?";
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)frames[i], &mod)) {
            GetModuleFileNameA(mod, name, MAX_PATH);
            const char* base = std::strrchr(name, '\\');
            std::fprintf(stderr, "    at %s+0x%llx\n", base ? base + 1 : name, (unsigned long long)((char*)frames[i] - (char*)mod));
        } else {
            std::fprintf(stderr, "    at %p\n", frames[i]);
        }
    }
#endif
    std::fflush(stderr);
}

} // namespace rt4
