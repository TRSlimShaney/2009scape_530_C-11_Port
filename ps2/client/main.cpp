// The client itself on a PlayStation 2, to see how long its logic and its interface take there. It logs in to a server that is
// only a recording, stands in Varrock's square while a crowd comes and fights, and ends with a table of the times. Nothing is
// drawn of the scene but a last picture: the console's own chips would do that (../main.cpp measures them), and not this.
//
// On the PC the same program makes the pack of the game's files first (see build.sh):
//   client-test <recording> <pack> [<folder with the cache>]
#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <malloc.h>

#include "Clocks.h"
#include "Disk.h"
#include "Layer.h"
#include "Recording.h"
#include "Samples.h"
#include "audio/PcmSound.h"
#include "client/Client.h"
#include "client/Loading.h"
#include "client/Client.h"
#include "client/Loading.h"
#include "config/ConsoleProfile.h"
#include "core/Errors.h"
#include "core/MemoryUse.h"
#include "core/OneThread.h"
#include "core/Options.h"
#include "core/Random.h"
#include "graphics/Rasteriser.h"
#include "net/LoginManager.h"
#include "platform/Platform.h"
#include "ui/Cheat.h"
#include "world/NpcList.h"
#include "world/PlayerList.h"
#include "world/PlayerSight.h"

#ifdef _EE
#include <debug.h>
#include <dma.h>
#include <draw.h>
#include <ee_debug.h>
#include <graph.h>
#include <gs_psm.h>
#include <kernel.h>
#include <timer.h>
extern "C" {
extern char _ftext[], _etext[];  // where the program is
extern const uint8_t recordingFile[], recordingEnd[], packFile[];
}
#endif

namespace {

using namespace rt4;

const int FROM[clocks::PHASES] = {-1, 5000, 20000, 35000};  // milliseconds of the recording
const int LENGTH = 9000;                                    // of each

recording::Player* s_player = nullptr;
Client* s_client = nullptr;
const int* s_picture = nullptr;
int s_width = 0, s_height = 0;
uint32_t s_hash = 0, s_hashes[6] = {};  // of the picture; and of its six parts, to see where a difference is
uint32_t s_started = 0;                  // the television's pictures when the first part began
uint64_t s_took = 0;                     // since then, by the processor's clock
int s_slow[clocks::PHASES] = {};         // pictures that took longer than SLOW_AFTER
const uint32_t SLOW_AFTER = 200;         // milliseconds
int s_people[clocks::PHASES] = {}, s_npcs[clocks::PHASES] = {};
int64_t s_heapPeak = 0;
const char* s_gather = nullptr;
std::string s_errors;  // the first few

// ---- the screen ----------------------------------------------------------------------------

void say(const char* format, ...) {
    va_list all;
    va_start(all, format);
#ifdef _EE
    scr_vprintf(format, all);
#else
    std::vprintf(format, all);
    std::fflush(stdout);
#endif
    va_end(all);
}

#ifdef _EE

[[noreturn]] void waitForGood() { for (;;) SleepThread(); }

volatile uint32_t& at(uint32_t address) { return *reinterpret_cast<volatile uint32_t*>(address); }

// Everything on the way to the picture as after switching on, whatever the program before was doing (as in ../main.cpp)
void startAnew() {
    at(0x10009000) = 0;  // VIF1's channel
    __asm__ volatile("ctc2 %0, $28\n\tsync.p" : : "r"(0x200));
    at(0x10003C10) = 1;  // VIF1
    at(0x10003000) = 1;  // GIF
    at(0x12001000) = 0x200;  // GS
    const uint32_t start = cpu_ticks();
    while (cpu_ticks() - start < 2949120) {}
    GsPutIMR(0xFF00);
}

int crashed(EE_RegFrame* registers) {
    init_scr();
    scr_printf("\n\n  THE CLIENT CRASHED\n\n  cause %08X  at %08X  address %08X\n  from %08X  stack %08X\n  a0 %08X  a1 %08X  v0 %08X  v1 %08X\n", (unsigned)registers->cause, (unsigned)registers->epc, (unsigned)registers->badvaddr,
               (unsigned)registers->ra[0], (unsigned)registers->sp[0], (unsigned)registers->a0[0], (unsigned)registers->a1[0], (unsigned)registers->v0[0], (unsigned)registers->v1[0]);
    scr_printf("\n  the stack:\n");
    const uint32_t* stack = reinterpret_cast<const uint32_t*>(registers->sp[0] & ~3u);
    for (int i = 0, shown = 0; i < 2048 && shown < 48; i++) {
        if ((uint32_t)(uintptr_t)(stack + i) >= 0x02000000) break;
        if (stack[i] >= (uint32_t)(uintptr_t)_ftext && stack[i] < (uint32_t)(uintptr_t)_etext && (stack[i] & 3) == 0) scr_printf(++shown % 6 == 0 ? "  %08X\n" : "  %08X", (unsigned)stack[i]);
    }
    for (;;) {}
}

void showPicture() {
    if (s_picture == nullptr) return;
    int* const copy = static_cast<int*>(memalign(64, 512 * 448 * 4));
    if (copy == nullptr) return;
    for (int y = 0; y < 448; y++) {
        const int* const row = s_picture + y * s_height / 448 * s_width;
        for (int x = 0; x < 512; x++) {  // the middle of two neighbors
            const int from = x * (s_width - 1) / 512, a = row[from] >> 1 & 0x7F7F7F, b = row[from + 1] >> 1 & 0x7F7F7F, c = a + b;
            copy[y * 512 + x] = (int)(0x80000000u | (uint32_t)(c & 0xFF) << 16 | (uint32_t)(c & 0xFF00) | (uint32_t)(c >> 16 & 0xFF));
        }
    }
    graph_initialize(0, 512, 448, GS_PSM_32, 0, 0);
    dma_channel_initialize(DMA_CHANNEL_GIF, nullptr, 0);
    dma_channel_fast_waits(DMA_CHANNEL_GIF);
    static qword_t packet[128] __attribute__((aligned(64)));
    qword_t* end = draw_texture_transfer(packet, copy, 512, 448, GS_PSM_32, 0, 512);
    end = draw_texture_flush(end);
    FlushCache(0);
    dma_channel_send_chain(DMA_CHANNEL_GIF, packet, (int)(end - packet), 0, 0);
    dma_channel_wait(DMA_CHANNEL_GIF, 0);
    for (int i = 0; i < 100; i++) {  // for ten seconds
        const uint32_t start = cpu_ticks();
        while (cpu_ticks() - start < 29491200) {}
    }
}

#else

[[noreturn]] void waitForGood() {
    std::fflush(stdout);
    std::_Exit(0);
}

void showPicture() {
    if (s_picture == nullptr) return;
    std::FILE* const to = std::fopen("client-test.ppm", "wb");
    if (to == nullptr) return;
    std::fprintf(to, "P6\n%d %d\n255\n", s_width, s_height);
    for (int i = 0; i < s_width * s_height; i++) {
        const int c = s_picture[i];
        const uint8_t bytes[3] = {(uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c};
        std::fwrite(bytes, 1, 3, to);
    }
    std::fclose(to);
}

#endif

// ---- the results ---------------------------------------------------------------------------

void line(const char* name, clocks::Part part, bool isStep, int64_t* sums) {
    say("  %-21s", name);
    for (int phase = clocks::QUIET; phase < clocks::PHASES; phase++) {
        const clocks::Times& times = clocks::all[phase];
        const uint64_t count = std::max<uint32_t>(1, isStep ? times.steps : times.frames);
        const int64_t each = (int64_t)(times.parts[part] * 100 / count / clocks::ticksPerMillisecond());  // hundredths of a millisecond
        sums[phase] += each;
        say("%7d.%02d", (int)(each / 100), (int)(each % 100));
    }
    say("\n");
}

void sum(const char* name, const int64_t* sums) {
    say("  %-21s", name);
    for (int phase = clocks::QUIET; phase < clocks::PHASES; phase++) say("%7d.%02d", (int)(sums[phase] / 100), (int)(sums[phase] % 100));
    say("\n");
}

void worst(const char* name, uint32_t clocks::Times::*which) {
    say("  %-21s", name);
    for (int phase = clocks::QUIET; phase < clocks::PHASES; phase++) say("%8d  ", (int)(clocks::all[phase].*which / clocks::ticksPerMillisecond()));
    say("\n");
}

#ifdef _EE

// Two groups of functions beside each other, those with the most samples first
void showFunctions(const char* title, samples::Group left, const char* leftName, samples::Group right, const char* rightName) {
    say("\n  THE CLIENT 5: %s\n  %-34s%s\n", title, leftName, rightName);
    const int ROWS = 22;  // a television shows 28 lines in all
    static samples::Share shares[2][ROWS];
    for (int i = 0; i < ROWS; i++) shares[0][i] = samples::most(left, i);
    for (int i = 0; i < ROWS; i++) shares[1][i] = samples::most(right, i);
    for (int i = 0; i < ROWS; i++) {
        for (int side = 0; side < 2; side++) {
            const samples::Share& share = shares[side][i];
            if (share.name == nullptr) {
                say("%36s", "");
                continue;
            }
            const int tenths = (int)((int64_t)share.count * 1000 / std::max(1, samples::total(side == 0 ? left : right)));
            say("  %2d.%d %-28.28s ", tenths / 10, tenths % 10, share.name);
        }
        say("\n");
    }
    say("  %d samples%*s%d samples\n", samples::total(left), 18, "", samples::total(right));
}

void waitSeconds(uint32_t seconds) {
    for (uint32_t i = 0; i < seconds * 100; i++) {
        const uint32_t start = clocks::ticks();
        while (clocks::ticks() - start < 2949120) {}
    }
}

#endif

void showResults() {
    say("\n  THE CLIENT 5: milliseconds, %dx%d\n  %-21s%8s  %8s  %8s\n", s_width, s_height, "", "quiet", "crowd", "fight");
    say("  %-21s", "players, NPCs");
    for (int phase = clocks::QUIET; phase < clocks::PHASES; phase++) say("%5d,%3d ", s_people[phase], s_npcs[phase]);
    int64_t steps[clocks::PHASES] = {}, frames[clocks::PHASES] = {};
    say("\n  EACH STEP (50 a second)\n");
    line("packets", clocks::PACKETS, true, steps);
    line("players", clocks::PLAYERS, true, steps);
    line("NPCs", clocks::NPCS, true, steps);
    line("interface scripts", clocks::SCRIPTS, true, steps);
    line("the rest", clocks::STEP, true, steps);
    sum("together", steps);
    worst("longest", &clocks::Times::worstStep);
    say("  EACH PICTURE\n");
    line("interface", clocks::HUD, false, frames);
    line("minimap", clocks::MINIMAP, false, frames);
    line("making models", clocks::MODELS, false, frames);
    line("scene", clocks::SCENE, false, frames);
    line("the rest", clocks::FRAME, false, frames);
    sum("together", frames);
    line("posing, client's way", clocks::POSING, false, frames);
    worst("longest", &clocks::Times::worstFrame);
    if (!s_errors.empty()) say("\n%s", s_errors.c_str());
    say("  %-21s", "slow ones");
    for (int phase = clocks::QUIET; phase < clocks::PHASES; phase++) say("%8d  ", s_slow[phase]);
    say("\n  memory: %d KB used, %d at most, %d reads outside the pack\n", (int)(MemoryUse::bytes() >> 10), (int)(s_heapPeak >> 10), disk::missing);
    say("  check %08X:", (unsigned)s_hash);
    for (const uint32_t hash : s_hashes) say(" %04X", (unsigned)((hash >> 16 ^ hash) & 0xFFFF));
    const int tenths = (int)(s_took / clocks::ticksPerMillisecond() / 100), television = (int)((uint64_t)(samples::televised() - s_started) * 1001 / 6000);
    say("\n  all of it: %d.%d seconds, by the television %d.%d\n", tenths / 10, tenths % 10, television / 10, television % 10);
#ifndef _EE
    for (int phase = clocks::QUIET; phase < clocks::PHASES; phase++) say("steps %u, pictures %u, list %u, posing %u\n", clocks::all[phase].steps, clocks::all[phase].frames, clocks::all[phase].calls[clocks::TRIANGLES], clocks::all[phase].calls[clocks::POSING]);
    if (s_gather != nullptr) {
        const std::vector<uint8_t> pack = disk::makePack();
        std::FILE* const to = std::fopen(s_gather, "wb");
        if (to == nullptr || std::fwrite(pack.data(), 1, pack.size(), to) != pack.size() || std::fclose(to) != 0) say("can't write %s\n", s_gather);
        else say("the pack has %u bytes\n", (unsigned)pack.size());
    }
#endif
}

#ifdef _EE

void showPages() {
    for (int page = 0;; page = (page + 1) % 3) {
        init_scr();
        scr_setCursor(0);
        if (page == 0) showResults();
        else if (page == 1) showFunctions("the scene, percent", samples::SCENE, "scene", samples::MODELS, "making models");
        else showFunctions("the interface, percent", samples::HUD, "interface", samples::SLOW, "slow pictures, everything");
        say("  page %d of 3; samples by %s, %d elsewhere", page + 1, samples::source(), samples::lost());
        waitSeconds(page == 0 ? 30 : 25);
    }
}

#endif

// ---- the player ----------------------------------------------------------------------------

void show(const int* pixels, int width, int height) {
    s_picture = pixels;
    s_width = width;
    s_height = height;
}

void idle() {
    Client& client = *s_client;
    static int lastState = -1, lastPart = -1;
    static int64_t titleAt = 0, endAt = 0;
    static bool isStarted = false, isKeyDown = false;
    static uint32_t last = 0;
    const uint32_t now = clocks::ticks(), took = now - last;
    last = now;
    if (clocks::phase != clocks::START || s_took != 0) s_took += took;
    const bool isSlow = took / clocks::ticksPerMillisecond() >= SLOW_AFTER;
    samples::end(clocks::phase != clocks::START, isSlow);
    if (isSlow) s_slow[clocks::phase]++;
    client.cheats.displayFps = false;  // the memory isn't the same everywhere, and the picture has to be
    s_heapPeak = std::max(s_heapPeak, MemoryUse::takePeak());
    if (client.state != lastState) {
        lastState = client.state;
        titleAt = layer::now;
        say("  state %d, %d KB\n", lastState, (int)(MemoryUse::bytes() >> 10));
    }
    const int percent = client.state == Client::LOADING ? client.loading.percentage / 10 : -1;
    if (percent != lastPart && percent >= 0) say("  %d%%\n", percent * 10);
    lastPart = percent;
    if (client.state == Client::TITLE && !isStarted && layer::now - titleAt > 1000000000) {
        isStarted = true;
        say("  logging in\n");
        client.login.startLogin("porttest", "testpass1", 0);
    }
    const int64_t time = s_player->gameTime();
    if (client.state == Client::TITLE && layer::now - titleAt > 30000000000) {
        say("  It didn't log in: answer %d, step %d\n", client.login.reply, client.login.step);
        waitForGood();
    }
    if (time < 0) return clocks::restart();
    const bool isTurning = time > FROM[clocks::QUIET] && time % 6000 >= 5000;  // as whoever was recorded did
    if (isTurning != isKeyDown) {
        isKeyDown = isTurning;
        if (isKeyDown) layer::listener->keyPressed(96);
        else layer::listener->keyReleased(96);
    }
    clocks::phase = clocks::START;
    for (int phase = clocks::QUIET; phase < clocks::PHASES && client.state == Client::PLAYING; phase++) {
        if (time < FROM[phase] || time >= FROM[phase] + LENGTH) continue;
        if (s_people[phase] == 0) say("  part %d of 3\n", phase);
        if (s_people[clocks::QUIET] == 0) s_started = samples::televised();
        clocks::phase = (clocks::Phase)phase;
        s_people[phase] = client.players.size + 1;
        s_npcs[phase] = client.npcs.size;
    }
    if (endAt == 0 && time > FROM[clocks::FIGHT] + LENGTH && s_picture != nullptr) {
        endAt = layer::now;
        s_hash = 2166136261u;
        for (uint32_t& hash : s_hashes) hash = s_hash;
        for (int i = 0; i < s_width * s_height; i++) {
            const uint32_t color = (uint32_t)(s_picture[i] & 0xFFFFFF);
            uint32_t& part = s_hashes[i / s_width * 2 / s_height * 3 + i % s_width * 3 / s_width];
            part = (part ^ color) * 16777619u;
            s_hash = (s_hash ^ color) * 16777619u;
        }
        client.rasteriser.leavesOut = client.rasteriser.fillsAsChip = client.rasteriser.usesDepth = false;  // and now one picture with everything
        say("  a last picture\n");
    } else if (endAt != 0 && layer::now - endAt > 100000000) {
        layer::finish(0);
    }
    samples::begin();
    clocks::restart();
}

std::vector<uint8_t> wholeFile(const char* path) {
    std::vector<uint8_t> all;
    std::FILE* const file = std::fopen(path, "rb");
    if (file == nullptr) return all;
    uint8_t part[4096];
    while (const size_t length = std::fread(part, 1, sizeof part, file)) all.insert(all.end(), part, part + length);
    std::fclose(file);
    return all;
}

} // namespace

namespace layer {
void finish(int) {
    if (s_hash == 0) {  // before the end
#ifdef _EE
        const struct mallinfo heap = mallinfo();
        say("\n  THE CLIENT STOPPED\n  state %d, %d ms, %d KB used, heap %d KB with %d in use\n", s_client->state, (int)s_player->gameTime(), (int)(MemoryUse::bytes() >> 10), (int)(heap.arena >> 10), (int)(heap.uordblks >> 10));
#else
        say("\n  THE CLIENT STOPPED\n");
#endif
        waitForGood();
    }
    showPicture();
#ifdef _EE
    showPages();
#else
    showResults();
#endif
    waitForGood();
}
}

#ifdef _EE
// Neither files nor printing: both would wait for the console's second processor, whatever the program before left there.
extern "C" int __wrap__open(const char*, int, ...) {
    errno = ENOENT;
    return -1;
}
extern "C" int __wrap__write(int, const void*, size_t length) { return (int)length; }
#endif

extern "C" void __wrap__ZN3rt411reportErrorERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE(const std::string& what) {
    say("  %s\n", what.c_str());
    if (s_errors.size() < 300) s_errors += "  " + what + "\n";
}

int main(int argc, char** argv) {
#ifdef _EE
    (void)argc;
    (void)argv;
    startAnew();
    init_scr();
    scr_setCursor(0);
    ee_dbg_install(1);
    for (int cause = 1; cause <= 13; cause++) if (cause != 8 && cause != 9) ee_dbg_set_level1_handler(cause, crashed);  // not the system's calls
    say("\n\n  The game starts. This takes a few minutes.\n\n");
    samples::start();
    say("  samples by %s\n", samples::source());
    bool isCaught = false;
    try {
        throw IoError("a test");
    } catch (const std::exception&) {
        isCaught = true;
    }
    say(isCaught ? "  errors can be caught\n" : "  errors can't be caught\n");
    recording::Player player(std::vector<uint8_t>(recordingFile, recordingEnd));
    disk::usePack(packFile);
    options::set("clientHomeOverride", "pack/");
#else
    if (argc < 3) return 1;
    recording::Player player(wholeFile(argv[1]));
    std::vector<uint8_t> pack;
    if (argc > 3) {
        s_gather = argv[2];
        disk::useFolder(argv[3]);
        options::set("clientHomeOverride", argv[3]);
    } else {
        pack = wholeFile(argv[2]);
        disk::usePack(pack.data());
        std::vector<uint8_t>().swap(pack);
        options::set("clientHomeOverride", "pack/");
    }
#endif
    std::set_terminate([] {
        say("\n  THE CLIENT GAVE UP\n");
        try {
            if (std::current_exception()) std::rethrow_exception(std::current_exception());
        } catch (const std::exception& error) {
            say("  %s\n", error.what());
        } catch (...) {
        }
        waitForGood();
    });
    s_player = &player;
    platform::network = &player;
    layer::whenIdle = idle;
    layer::whenShown = show;
    seedRandomDouble(1);
    ConsoleProfile::turn(true, true);
    ConsoleProfile::setLargeView(true);
    MemoryUse::start();
    OneThread::turn(true);
    PcmSound::packsSamples = true;
    static Owned<Client> client = makeOwned<Client>();
    s_client = client.get();
    client->rasteriser.fillsAsChip = client->rasteriser.usesDepth = client->rasteriser.leavesOut = true;
    client->playerSight.isOn = false;  // it looks at the picture, which isn't there: everybody counts as seen
    client->start({});
    layer::finish(1);
}
