// The client for a PlayStation 2: SD's picture, drawn by the graphics chip and vector unit 1. README.md says what it needs.
#include <cstdint>
#include <cstdio>
#include <exception>
#include <string>
#include <unistd.h>
#include <vector>

#include <debug.h>
#include <delaythread.h>
#include <ee_debug.h>
#include <kernel.h>

#include "Controller.h"
#include "Drive.h"
#include "Modules.h"
#include "Sound.h"
#include "Ticks.h"
#include "Typing.h"
#include "audio/PcmSound.h"
#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "core/ErrorLog.h"
#include "core/Files.h"
#include "core/MemoryUse.h"
#include "core/MonotonicClock.h"
#include "core/OneThread.h"
#include "core/Options.h"
#include "core/PortFile.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareRaster.h"
#include "platform/Gamepad.h"
#include "ps2/client/Chain.h"
#include "ps2/client/Layer.h"
#include "ps2/client/Live.h"
#include "ps2/client/Screen.h"
#include "world/PlayerSight.h"

using namespace rt4;

extern "C" const char _ftext, _etext;  // the program's functions
// Only for the names of types in the library's message about something that wasn't caught; gaveUp() writes its own. It would take 40 KB.
extern "C" char* __cxa_demangle(const char*, char*, size_t*, int* status) {
    if (status != nullptr) *status = -1;
    return nullptr;
}

namespace rt4 {
MemoryUse::Heap heapForUse();  // Malloc.cpp
}

namespace {

void tell(const char* text) {
    scr_printf("  %s\n", text);
    std::printf("%s\n", text);
}

[[noreturn]] void stop(const char* why) {
    init_scr();
    tell("\n\n");  // below what a television may cut off
    tell("THE CLIENT STOPPED\n");
    tell(why);
    if (!lastError().empty()) tell(("The last error: " + lastError()).c_str());
    for (;;) SleepThread();
}

// After something that the processor can't do, such as reading what isn't there. The numbers are for rt4-names.elf (addr2line).
EE_RegFrame s_atCrash;
alignas(16) uint8_t s_crashStack[32 * 1024];  // the other one may be what is wrong

[[noreturn]] void showCrash() {
    const EE_RegFrame& now = s_atCrash;
    init_scr();
    scr_printf("\n\n  THE CLIENT CRASHED\n\n  cause %08X  at %08X  address %08X\n  from %08X  stack %08X\n  a0 %08X  a1 %08X  v0 %08X  v1 %08X\n\n  The stack:\n", (unsigned)now.cause, (unsigned)now.epc, (unsigned)now.badvaddr,
               (unsigned)now.ra[0], (unsigned)now.sp[0], (unsigned)now.a0[0], (unsigned)now.a1[0], (unsigned)now.v0[0], (unsigned)now.v1[0]);
    const uint32_t stack = now.sp[0] & ~3u;
    int shown = 0;
    for (uint32_t at = stack; at < stack + 8192 && at < 0x2000000 && at >= 0x100000 && shown < 24; at += 4) {  // what may be places of calls
        const uint32_t word = *reinterpret_cast<const uint32_t*>(at);
        if (word < reinterpret_cast<uintptr_t>(&_ftext) || word >= reinterpret_cast<uintptr_t>(&_etext) || word % 4 != 0) continue;
        scr_printf("  %08X%s", (unsigned)word, ++shown % 4 == 0 ? "\n" : "");
    }
    if (!lastError().empty()) scr_printf("\n\n  The last error: %s\n", lastError().c_str());
    for (;;) SleepThread();
}

// Nothing of the system works before this has returned, and it returns into showCrash.
int crashed(EE_RegFrame* registers) {
    s_atCrash = *registers;
    registers->epc = (uint32_t)reinterpret_cast<uintptr_t>(showCrash);
    registers->sp[0] = (uint32_t)reinterpret_cast<uintptr_t>(s_crashStack + sizeof s_crashStack - 64);
    return 0;
}

void catchCrashes() {
    ee_dbg_install(1);
    for (int cause = 1; cause <= 13; cause++) if (cause != 8 && cause != 9) ee_dbg_set_level1_handler(cause, crashed);  // not the system's calls
}

void gaveUp() {
    try {
        if (std::current_exception()) std::rethrow_exception(std::current_exception());
    } catch (const std::exception& error) {
        stop(error.what());
    } catch (...) {
    }
    stop("for an unknown reason");
}

// Words on a thread's stack that may be where calls return to: what comes before them is a call
std::vector<uint32_t> callsOn(const ee_thread_status_t& thread) {
    std::vector<uint32_t> calls;
    const uint32_t first = (uint32_t)reinterpret_cast<uintptr_t>(&_ftext), end = (uint32_t)reinterpret_cast<uintptr_t>(&_etext);
    const uint32_t* const stack = static_cast<const uint32_t*>(thread.stack);
    for (int i = 0; i < thread.stack_size / 4; i++) {
        const uint32_t word = stack[i];
        if (word % 4 != 0 || word < first + 8 || word >= end) continue;
        const uint32_t call = *reinterpret_cast<const uint32_t*>((uintptr_t)word - 8);
        if (call >> 26 == 3 || (call >> 26 == 0 && (call & 0x3F) == 9)) calls.push_back(word);
    }
    return calls;
}

// If the game doesn't go on any more: where it is, for freeze.txt beside it and then for the television. The numbers are for
// rt4-names.elf, too.
void watch() {
    for (;;) {
        const ticks::Moment* const moments = ticks::waitForSilence();
        std::string text = "THE CLIENT FROZE\n";
        char line[160];
        ee_thread_status_t game = {};
        for (int thread = 1; thread < 32; thread++) {
            ee_thread_status_t now = {};
            if (ReferThreadStatus(thread, &now) < 0 || now.func == nullptr) continue;
            if (thread == ticks::gameThread()) game = now;
            std::snprintf(line, sizeof line, "%s %d: state %X waits %X for %u priority %d at first %06X\n", thread == ticks::gameThread() ? "game" : "thread", thread, (unsigned)now.status, (unsigned)now.waitType,
                          (unsigned)now.waitId, now.current_priority, (unsigned)reinterpret_cast<uintptr_t>(now.func));
            text += line;
        }
        text += "running:\n";
        for (int i = 0; i < ticks::MOMENTS; i++) {
            std::snprintf(line, sizeof line, " %X:%06X:%06X%s", (unsigned)moments[i].thread, (unsigned)moments[i].place, (unsigned)moments[i].from, i % 4 == 3 ? "\n" : "");
            text += line;
        }
        text += "stack:\n";
        // The stack grows downwards: the last calls come first, after what is left of earlier ones.
        int shown = 0;
        for (const uint32_t call : callsOn(game)) {
            if (shown == 160) break;
            std::snprintf(line, sizeof line, " %06X%s", (unsigned)call, ++shown % 8 == 0 ? "\n" : "");
            text += line;
        }
        text += "\n";
        std::printf("%s", text.c_str());
        PortFile::write("freeze.txt", text);
        while (ticks::silentFor() >= 12 && ticks::silentFor() < 30) DelayThread(500000);
        if (ticks::silentFor() < 30) continue;  // it was only slow
        init_scr();
        scr_printf("\n\n%s\n%s", text.substr(text.find("stack:"), 700).c_str(), text.substr(0, 1400).c_str());
        for (;;) SleepThread();
    }
}

} // namespace

namespace layer {
void finish(int) { stop("It ended."); }
}

int main(int argc, char** argv) {
    modules::startAnew();
    init_scr();
    scr_setCursor(0);
    std::set_terminate(gaveUp);
    catchCrashes();
    tell("");
    tell("2009scape");
    chain::reserve();
    modules::loadDrives();
    const std::string folder = drive::findGame(argc > 0 ? argv[0] : nullptr, tell);
    if (folder.empty()) stop("There is no folder with cache/runescape/main_file_cache.dat2, neither beside this program nor as rt4/ on a drive.");
    tell(("The game is in " + folder).c_str());
    drive::useFolder(folder);
    chdir(folder.c_str());  // for config.json
    for (const char* const name : {"console_media.dat", "console_places.dat", "simple_models.dat"}) {  // without them it would have to make all of it as it goes
        std::FILE* const file = files::open(std::string("cache/runescape/") + name, "rb");
        if (file == nullptr) stop((std::string("cache/runescape/") + name + " isn't there. On a computer, rt4-media makes it from the game's files: see README.md.").c_str());
        std::fclose(file);
    }
    options::set("clientHomeOverride", folder);
    modules::loadDevices();
    ticks::start();
    ticks::startThread(watch, 16 * 1024, ticks::WATCHING_PRIORITY);
    controller::start();
    sound::start();
    sound::startChip();

    ConsoleProfile::turn(true, true);
    ConsoleProfile::setLargeView(true);
    platform::Gamepad::nameLikePlayStation(true);
    MemoryUse::askHeap(heapForUse());
    OneThread::turn(true);
    PcmSound::packsSamples = true;
    static Owned<Client> client = makeOwned<Client>();
    client->rasteriser.fillsAsChip = client->rasteriser.usesDepth = client->rasteriser.leavesOut = true;
    client->playerSight.isOn = false;  // it looks at the picture, which isn't there: everybody counts as seen
    screen::start(*client, nullptr);
    layer::whenShown = screen::showPlain;
    layer::whenFilled = [](const platform::Window::Box& area, int rgb) { screen::fill(area, client->canvasWidth, client->canvasHeight, rgb); };
    layer::whenIdle = [] {
        ticks::alive();
#ifdef PROFILE
        static int64_t last = MonotonicClock::nanoseconds();
        const int64_t now = MonotonicClock::nanoseconds();
        if (now - last > 150000000) std::printf("PAUSE %d ms, state %d\n", (int)((now - last) / 1000000), (int)client->state);
        last = now;
#endif
        screen::sendFills();
        typing::work(*client);
    };
    client->raster.screenPainter = &screen::painter();
    client->rasteriser.taker = &screen::scene();
    client->start({});
    layer::finish(0);
}
