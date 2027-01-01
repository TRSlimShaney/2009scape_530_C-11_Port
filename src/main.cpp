// Entry point. The main thread owns the platform layer (SDL) and runs its event loop;
// Client::start creates the window and starts the game's thread, or with OneThread runs the game itself.
//
//   rt4 [-Dkey=value ...] [--config <path>] [--help] [worldListId modeWhat language game]
//
// -D options set what core/Options.h reads (clientFps, clientHomeOverride, ...).
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <exception>
#include <memory>
#include <string>
#include <vector>
#include "core/Errors.h"
#include "platform/Gamepad.h"
#include "platform/Platform.h"
#include "config/ConsoleProfile.h"
#include "core/MemoryUse.h"
#include "core/OneThread.h"
#include "core/Options.h"
#include "audio/PcmSound.h"
#include "client/Client.h"
#include "graphics/ChipScreen.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareRaster.h"
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif


int main(int argc, char** argv) {
    platform::keepArguments(argv);
    std::vector<std::string> rest;
    for (int i = 1; i < argc; ++i) {
        if (std::strncmp(argv[i], "-D", 2) == 0) {
            std::string kv(argv[i] + 2);
            std::string::size_type eq = kv.find('=');
            rt4::options::set(kv.substr(0, eq), eq == std::string::npos ? std::string() : kv.substr(eq + 1));
        } else {
            rest.push_back(argv[i]);
        }
    }
    std::string console;
    if (rt4::options::get("rt4.console", console)) {
        rt4::ConsoleProfile::turn(true, console == "sd");
        platform::Gamepad::nameLikePlayStation(console == "sd");
        std::string view;
        rt4::ConsoleProfile::setLargeView(!rt4::options::get("rt4.sdView", view) || view != "small");
        rt4::MemoryUse::start();
        rt4::OneThread::turn(true);
    }
    std::string chip;
    const bool fillsAsChip = rt4::options::get("rt4.chip", chip);
    std::string depth;
    const bool usesDepth = rt4::options::get("rt4.depth", depth);
    std::string oneThread;
    std::string samples;
    rt4::PcmSound::packsSamples = !rt4::options::get("rt4.samples", samples) || samples != "whole";
    if (rt4::options::get("rt4.oneThread", oneThread)) rt4::OneThread::turn(oneThread != "off");
    // With RT4_TRACE=terminate or RT4_TRACE=crash (or *), an uncaught C++ exception or a crash
    // prints the native stack first.
    std::set_terminate([]() {
        rt4::traceError("std::terminate");
        std::abort();
    });
#if defined(_WIN32)
    SetUnhandledExceptionFilter([](EXCEPTION_POINTERS* info) __attribute__((stdcall)) -> LONG {
        char what[64];
        std::snprintf(what, sizeof what, "crash: exception 0x%08lx", (unsigned long)info->ExceptionRecord->ExceptionCode);
        rt4::traceError(what);
        return EXCEPTION_CONTINUE_SEARCH;
    });
#endif
    if (!platform::init()) return 1;
    rt4::Owned<rt4::Client> client;
    try {
        client = rt4::makeOwned<rt4::Client>();
        client->rasteriser.fillsAsChip = fillsAsChip || usesDepth;
        client->rasteriser.usesDepth = usesDepth;
        // SD's picture as a PlayStation 2's chip draws it, at the television's size
        std::string native;
        std::unique_ptr<rt4::ChipScreen> screen;
        if (rt4::ConsoleProfile::isSd() && rt4::options::get("rt4.native", native)) {
            screen.reset(new rt4::ChipScreen(*client, rt4::ConsoleProfile::SD_OUTPUT_WIDTH, rt4::ConsoleProfile::SD_OUTPUT_HEIGHT));
            client->raster.screenPainter = &screen->painter;
        }
        client->start(rest);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "rt4: uncaught %s\n", e.what());
        return 1;
    }
    platform::runEventLoop();
}
