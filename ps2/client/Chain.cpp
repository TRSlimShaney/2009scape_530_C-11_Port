#include "Chain.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <malloc.h>

#include "Clocks.h"

#ifdef _EE
#include <debug.h>
#include <graph.h>
#include <gs_psm.h>
#include <kernel.h>
#include <timer.h>
extern "C" {
extern const uint32_t VuPrograms[], VuProgramsEnd[], VuShared[], VuPlain[], VuTextured[], VuCopied[];
}
#else
#include "SceneChip.h"
#include "ps2/Hardware.h"
#endif

namespace chain {

Counts counts;
bool drawsAll = false;

namespace {

enum : uint32_t { UNTIL_DRAWN = 0x11000000, DIRECT = 0x50000000 };

ps2::Room* s_rooms[2] = {};
std::vector<void*> s_toFree[2];
int s_now = 0, s_number = 0;
const ps2::Target s_noTarget = {DEPTHS, {}};

void put(const uint64_t* words, int count) {
    uint32_t* const to = room().next();
    to[0] = 1u << 28 | (uint32_t)count;
    to[1] = 0;
    to[2] = UNTIL_DRAWN;
    to[3] = DIRECT | (uint32_t)count;
    std::memcpy(to + 4, words, (size_t)count * 16);
    room().take(to + 4 + count * 4);
}

void giveBack(void* memory) {
#ifdef _EE
    std::free(memory);
#else
    _aligned_free(memory);
#endif
}

void clear(ps2::Room& room) {
    room.clear();
    ps2::Pieces(programs(), s_noTarget).setUpUnit(room);
}

#ifdef _EE

volatile uint32_t& at(uint32_t address) { return *reinterpret_cast<volatile uint32_t*>(address); }
enum : uint32_t { VIF1_CHCR = 0x10009000, VIF1_QWC = 0x10009020, VIF1_TADR = 0x10009030, VIF1_STAT = 0x10003C00, VIF1_FBRST = 0x10003C10, GIF_CTRL = 0x10003000, GIF_STAT = 0x10003020, GIF_TAG0 = 0x10003040, CHIP_CSR = 0x12001000 };
volatile int s_toShow = -1;       // the page of the picture that is being drawn
volatile bool s_isBusy = false;

bool isDrawn() { return (at(VIF1_CHCR) & 0x100) == 0 && (at(CHIP_CSR) & 2) != 0; }

[[noreturn]] void stop() {
    uint32_t unit;
    __asm__ volatile("cfc2 %0, $29" : "=r"(unit));
    const uint32_t input = at(VIF1_STAT), channel = at(VIF1_CHCR), next = at(VIF1_TADR), left = at(VIF1_QWC), toChip = at(GIF_STAT), chip = at(CHIP_CSR);
    at(GIF_CTRL) = 8;  // the tag can only be read while it pauses
    __asm__ volatile("sync.l");
    uint32_t tag[4];
    for (int i = 0; i < 4; i++) tag[i] = at(GIF_TAG0 + (uint32_t)i * 16);
    at(GIF_CTRL) = 1;
    at(CHIP_CSR) = 0x200;
    init_scr();
    scr_printf("\n\n  THE CHIP STOPPED in chain %d of %d KB from %08X\n\n  input %08X  channel %08X  next %08X  left %08X\n  to the chip %08X  chip %08X  unit %08X\n  tag %08X %08X %08X %08X\n", s_number, (int)(s_rooms[s_now ^ 1]->used() >> 10), (unsigned)addressOf(s_rooms[s_now ^ 1]->start()),
               (unsigned)input, (unsigned)channel, (unsigned)next, (unsigned)left, (unsigned)toChip, (unsigned)chip, (unsigned)unit, (unsigned)tag[0], (unsigned)tag[1], (unsigned)tag[2], (unsigned)tag[3]);
    for (;;) SleepThread();
}

void waitUntilDrawn() {
    if (!s_isBusy) return;
    const clocks::Scope scope(clocks::WAITING);
    const uint32_t start = cpu_ticks();
    while (!isDrawn()) {
        for (const uint32_t asked = cpu_ticks(); cpu_ticks() - asked < 3000;) {}  // gently: it has the same way to the memory
        if (cpu_ticks() - start > 294912000) stop();
    }
}

void begin(uint32_t address, int page) {
    poll();
    FlushCache(0);  // the controller reads the memory itself
    at(CHIP_CSR) = 2;  // forgets the last FINISH
    at(VIF1_QWC) = 0;
    at(VIF1_TADR) = address;
    at(VIF1_CHCR) = 0x145;  // from memory, as a chain, with what is beside the tags
    s_isBusy = true;
    s_toShow = page;
}

void loadPrograms() {
    const int pairs = (int)((const uint8_t*)VuProgramsEnd - (const uint8_t*)VuPrograms) / 8, most = 256;  // at a time
    uint32_t* const chain = static_cast<uint32_t*>(memalign(64, (size_t)(pairs / 2 + pairs / most + 4) * 16));
    uint32_t* to = chain;
    for (int done = 0; done < pairs; done += most) {
        const int count = std::min(pairs - done, +most), quadwords = (count + 1) / 2;
        std::memset(to, 0, (size_t)(quadwords + 1) * 16);
        to[0] = 1u << 28 | (uint32_t)quadwords;
        to[3] = 0x4A000000 | (uint32_t)(count & 0xFF) << 16 | (uint32_t)done;
        std::memcpy(to + 4, VuPrograms + done * 2, (size_t)count * 8);
        to += (quadwords + 1) * 4;
    }
    std::memset(to, 0, 16);
    to[0] = 7u << 28;
    __asm__ volatile("ctc2 %0, $28\n\tsync.p" : : "r"(0x200));  // stops the unit and
    at(VIF1_FBRST) = 1;  // its input, whatever they did
    FlushCache(0);
    at(VIF1_QWC) = 0;
    at(VIF1_TADR) = addressOf(chain);
    at(VIF1_CHCR) = 0x145;
    const uint32_t start = cpu_ticks();
    while ((at(VIF1_CHCR) & 0x100) != 0) if (cpu_ticks() - start > 294912000) stop();
    std::free(chain);
}

#else

const hardware::Assembled* s_programs = nullptr;
SceneChip* s_chip = nullptr;
hardware::Unit* s_unit = nullptr;
hardware::Input* s_input = nullptr;

void waitUntilDrawn() {}

void begin(uint32_t address, int) {
    static const int copied = s_programs->program("VuCopied");
    s_input->onlyProgram = drawsAll || s_number % 16 == 0 ? -1 : copied;
    hardware::follow(address, *s_input, [](uint32_t from, int quadwords) {
        if ((from & 15) != 0) hardware::fail("a tag that isn't at a quadword", from);
        const uint32_t* const words = reinterpret_cast<const uint32_t*>((uintptr_t)from);
        return std::vector<uint32_t>(words, words + quadwords * 4);
    });
    if (!s_input->isEmpty() || !s_chip->isFinished) hardware::fail("the chain never ends");
    s_chip->isFinished = false;
}

#endif

void go(int page) {
    static const uint64_t FINISHED[] = {(uint64_t)1 << 60 | 1 << 15 | 1, 0xE, 1, 0x61};
    put(FINISHED, 2);
    ps2::Room& made = room();
    ps2::Pieces::finish(made);
    waitUntilDrawn();
    for (void* const memory : s_toFree[s_now ^ 1]) giveBack(memory);
    s_toFree[s_now ^ 1].clear();
    begin(made.addressOf(made.start()), page);
    counts.sent++;
    counts.bytes += made.used();
    counts.most = std::max(counts.most, made.used());
    s_number++;
    s_now ^= 1;
    clear(room());
}

} // namespace

void* take(size_t bytes) {
#ifdef _EE
    return memalign(64, bytes);
#else
    return _aligned_malloc(bytes, 64);
#endif
}

void reserve() {
    for (ps2::Room*& each : s_rooms) {
        void* const memory = take(ROOM);
        each = new ps2::Room(memory, addressOf(memory), ROOM - 256);  // and a little for the end
    }
}

void start(rt4::Client& client, const char* programsFile) {
    (void)client;
    (void)programsFile;
#ifdef _EE
    graph_initialize(0, WIDTH, HEIGHT, GS_PSM_32, 0, 0);
    loadPrograms();
#else
    static_assert(sizeof(void*) == 4, "addresses have 32 bits there");
    std::FILE* const file = std::fopen(programsFile, "rb");
    if (file == nullptr) hardware::fail(programsFile);
    std::vector<uint8_t> all(1 << 20);
    all.resize(std::fread(all.data(), 1, all.size(), file));
    std::fclose(file);
    s_programs = new hardware::Assembled(all);
    s_chip = new SceneChip(client, WIDTH, HEIGHT);
    s_unit = new hardware::Unit(s_programs->code, *s_chip);
    s_input = new hardware::Input(*s_unit, *s_chip);
#endif
    for (ps2::Room* const each : s_rooms) clear(*each);
}

ps2::Programs programs() {
#ifdef _EE
    const auto place = [](const uint32_t* program) { return (int)((const uint8_t*)program - (const uint8_t*)VuPrograms) / 8; };
    return {place(VuShared), place(VuPlain), place(VuTextured), place(VuCopied)};
#else
    return {s_programs->program("VuShared"), s_programs->program("VuPlain"), s_programs->program("VuTextured"), s_programs->program("VuCopied")};
#endif
}

ps2::Room& room() { return *s_rooms[s_now]; }
int number() { return s_number; }

uint32_t addressOf(const void* memory) {
#ifdef _EE
    return (uint32_t)reinterpret_cast<uintptr_t>(memory) & 0x1FFFFFFF;
#else
    return (uint32_t)reinterpret_cast<uintptr_t>(memory);
#endif
}

void direct(const uint64_t* words, int count) {
    if (!room().hasRoom((size_t)(count + 1) * 16)) {
        counts.split++;
        go(-1);
    }
    put(words, count);
}

void send() {
    counts.split++;
    go(-1);
}

void finish(int page) { go(page); }
void freeLater(void* memory) { s_toFree[s_now].push_back(memory); }

#ifdef _EE
void poll() {
    const int page = s_toShow;
    if (page < 0 || !isDrawn()) return;
    s_toShow = -1;
    graph_set_framebuffer_filtered(page * 2048, WIDTH, GS_PSM_32, 0, 0);
}
int pixel(int, int, int) { return 0; }
#else
void poll() {}
int pixel(int page, int x, int y) { return s_chip->at(page, x, y); }
#endif

} // namespace chain
