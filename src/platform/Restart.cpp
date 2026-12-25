// Starting the program again as it leaves (Platform.h).
#include "platform/Platform.h"

#include <atomic>
#include <cstdio>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <string>
#include <vector>
#else
#include <unistd.h>
#endif

namespace platform {

namespace {
char** g_arguments = nullptr;
std::atomic<bool> g_restart(false);
} // namespace

void keepArguments(char** argv) { g_arguments = argv; }

void restartOnExit() { g_restart = true; }

void startAgainIfAsked() {
    if (!g_restart) return;
#ifdef _WIN32
    std::vector<wchar_t> program(32768);
    GetModuleFileNameW(nullptr, program.data(), (DWORD)program.size());
    const std::wstring line(GetCommandLineW());
    std::vector<wchar_t> command(line.c_str(), line.c_str() + line.size() + 1);  // it may be written to
    STARTUPINFOW start;
    PROCESS_INFORMATION started;
    ZeroMemory(&start, sizeof start);
    start.cb = sizeof start;
    // the new one gets none of this one's open files and sockets
    if (!CreateProcessW(program.data(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start, &started))
        std::fprintf(stderr, "platform: can't start again (error %lu)\n", (unsigned long)GetLastError());
#else
    if (g_arguments) execvp(g_arguments[0], g_arguments);
    std::perror("platform: can't start again");
#endif
}

} // namespace platform
