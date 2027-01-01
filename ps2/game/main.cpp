// The client for a PlayStation 2: SD's picture, drawn by the graphics chip and vector unit 1. README.md says what it needs.
#include <cstdio>
#include <exception>
#include <string>
#include <unistd.h>

#include <debug.h>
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
#include "core/MemoryUse.h"
#include "core/OneThread.h"
#include "core/Options.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareRaster.h"
#include "platform/Gamepad.h"
#include "ps2/client/Chain.h"
#include "ps2/client/Layer.h"
#include "ps2/client/Live.h"
#include "ps2/client/Screen.h"
#include "world/PlayerSight.h"

using namespace rt4;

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
    tell("");
    tell("THE CLIENT STOPPED");
    tell(why);
    if (!lastError().empty()) tell(("The last error: " + lastError()).c_str());
    for (;;) SleepThread();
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

} // namespace

namespace layer {
void finish(int) { stop("It ended."); }
}

int main(int argc, char** argv) {
    modules::startAnew();
    init_scr();
    scr_setCursor(0);
    std::set_terminate(gaveUp);
    tell("");
    tell("2009scape");
    chain::reserve();
    modules::loadDrives();
    const std::string folder = drive::findGame(argc > 0 ? argv[0] : nullptr, tell);
    if (folder.empty()) stop("There is no folder with cache/runescape/main_file_cache.dat2, neither beside this program nor as rt4/ on a drive.");
    tell(("The game is in " + folder).c_str());
    drive::useFolder(folder);
    chdir(folder.c_str());  // for config.json
    options::set("clientHomeOverride", folder);
    modules::loadDevices();
    ticks::start();
    controller::start();
    sound::start();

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
        screen::sendFills();
        typing::work(*client);
    };
    client->raster.screenPainter = &screen::painter();
    client->rasteriser.taker = &screen::scene();
    client->start({});
    layer::finish(0);
}
