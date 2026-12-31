// The test program for a PlayStation 2: draws one saved scene of the game by way of vector unit 1, and shows how long the
// processor, the unit and the graphics chip take for it. The scene is inside the program (build.sh), so it needs no drive.
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <malloc.h>
#include <vector>

#include <debug.h>
#include <dma.h>
#include <draw.h>
#include <graph.h>
#include <gs_psm.h>
#include <kernel.h>
#include <timer.h>

#include "Frame.h"
#include "Poses.h"

extern "C" {
extern const uint8_t sceneFile[];
extern const uint32_t VuPrograms[], VuProgramsEnd[], VuShared[], VuPlain[], VuTextured[], VuCopied[];
extern unsigned char msx[];  // libdebug's letters: 8 bytes each
}

namespace {

using ps2::Frame;
using ps2::Room;
using ps2::Target;

const int PICTURE_PAGES = Target::WIDTH * Target::HEIGHT / 2048;  // each has 2048 words
const int FIRST_TEXTURE_PAGE = PICTURE_PAGES * 3, PAGES = 512;    // two pictures and the depths come before
const uint32_t TICKS_PER_SECOND = 294912000;

volatile uint32_t& at(uint32_t address) { return *reinterpret_cast<volatile uint32_t*>(address); }
enum : uint32_t { VIF1_CHCR = 0x10009000, VIF1_QWC = 0x10009020, VIF1_TADR = 0x10009030, VIF1_STAT = 0x10003C00, VIF1_FBRST = 0x10003C10, GIF_CTRL = 0x10003000, GIF_STAT = 0x10003020, GIF_TAG0 = 0x10003040, GIF_CNT = 0x10003080, CHIP_CSR = 0x12001000 };

uint32_t addressOf(const void* memory) { return (uint32_t)reinterpret_cast<uintptr_t>(memory) & 0x1FFFFFFF; }

// Shows it for good, with the console's own letters
[[noreturn]] void stop(const char* format, ...) {
    init_scr();
    va_list all;
    va_start(all, format);
    scr_printf("\n\n  THE TEST STOPPED\n\n  ");
    scr_vprintf(format, all);
    va_end(all);
    for (;;) SleepThread();
}

// ---- drawing -------------------------------------------------------------------------------

void send(uint32_t chain) {
    FlushCache(0);  // the DMA controller reads the memory itself
    at(CHIP_CSR) = 2;  // forgets the last FINISH
    at(VIF1_QWC) = 0;
    at(VIF1_TADR) = chain;
    at(VIF1_CHCR) = 0x145;  // from memory, as a chain, with what is beside the tags
}

uint32_t unitState() {
    uint32_t state;
    __asm__ volatile("cfc2 %0, $29" : "=r"(state));
    return state;
}

enum Waiting {
    BUSY,    // asks the chip again and again
    GENTLE,  // asks the DMA controller now and then, and the chip only when that is done
    NO_CHIP  // for the unit alone, when its programs send nothing
};

bool isDrawn(Waiting waiting) {
    if (waiting == BUSY) return (at(CHIP_CSR) & 2) != 0 && (at(VIF1_CHCR) & 0x100) == 0;
    const uint32_t start = cpu_ticks();
    while (cpu_ticks() - start < 3000) {}
    if ((at(VIF1_CHCR) & 0x100) != 0) return false;
    return waiting == GENTLE ? (at(CHIP_CSR) & 2) != 0 : (at(VIF1_STAT) & 0x1F000007) == 0 && (unitState() & 0x100) == 0;
}

struct Stall {  // what everything was doing when a picture wasn't finished
    uint32_t input, channel, next, toChip, chip, unit, tag[4], left;
};

bool waitForChip(Waiting waiting, Stall& stall) {
    const uint32_t start = cpu_ticks();
    while (!isDrawn(waiting)) {
        if (cpu_ticks() - start < TICKS_PER_SECOND / 2) continue;
        stall.input = at(VIF1_STAT);
        stall.channel = at(VIF1_CHCR);
        stall.next = at(VIF1_TADR);
        stall.toChip = at(GIF_STAT);
        stall.chip = at(CHIP_CSR);
        stall.unit = unitState();
        at(GIF_CTRL) = 8;  // the rest can only be read while it pauses
        __asm__ volatile("sync.l");
        for (int i = 0; i < 4; i++) stall.tag[i] = at(GIF_TAG0 + (uint32_t)i * 16);
        stall.left = at(GIF_CNT);
        at(GIF_CTRL) = 0;
        return false;
    }
    return true;
}

// Without "sends" they work as always, but hand nothing to the chip.
void loadPrograms(bool sends) {
    const int pairs = (int)((const uint8_t*)VuProgramsEnd - (const uint8_t*)VuPrograms) / 8, most = 256;  // at a time
    uint32_t* const chain = static_cast<uint32_t*>(memalign(64, (size_t)(pairs / 2 + pairs / most + 4) * 16));
    uint32_t* to = chain;
    for (int done = 0; done < pairs; done += most) {
        const int count = pairs - done < most ? pairs - done : most, quadwords = (count + 1) / 2;
        std::memset(to, 0, (size_t)(quadwords + 1) * 16);
        to[0] = 1u << 28 | (uint32_t)quadwords;
        to[3] = 0x4A000000 | (uint32_t)(count & 0xFF) << 16 | (uint32_t)done;
        std::memcpy(to + 4, VuPrograms + done * 2, (size_t)count * 8);
        for (int i = 0; i < count && !sends; i++) {
            uint32_t& lower = to[4 + i * 2];
            if (lower >> 25 == 0x40 && (lower & 0x7FF) == 0x6FC) lower = 0x8000033C;  // XGKICK to nothing
        }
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
    while ((at(VIF1_CHCR) & 0x100) != 0) if (cpu_ticks() - start > TICKS_PER_SECOND) stop("The vector unit doesn't take its programs.\n");
    std::free(chain);
}

// Everything on the way to the picture as after switching on, whatever it was doing
void startAnew() {
    at(VIF1_CHCR) = 0;
    at(VIF1_FBRST) = 1;
    __asm__ volatile("ctc2 %0, $28\n\tsync.p" : : "r"(0x200));
    at(GIF_CTRL) = 1;
    *reinterpret_cast<volatile uint64_t*>(CHIP_CSR) = 0x200;
    const uint32_t start = cpu_ticks();
    while (cpu_ticks() - start < TICKS_PER_SECOND / 100) {}
    GsPutIMR(0xFF00);  // no interrupts from it
    graph_initialize(0, Target::WIDTH, Target::HEIGHT, GS_PSM_32, 0, 0);
}

void upload(const void* pixels, int width, int height, int kind, int address, int across) {
    static qword_t packet[64] __attribute__((aligned(64)));
    qword_t* end = draw_texture_transfer(packet, const_cast<void*>(pixels), width, height, kind, address, across);
    end = draw_texture_flush(end);
    FlushCache(0);
    dma_channel_send_chain(DMA_CHANNEL_GIF, packet, (int)(end - packet), 0, 0);
    dma_channel_wait(DMA_CHANNEL_GIF, 0);
}

// The scene's textures to the chip's memory. Each takes one or two pages, and its colors a quarter of a kilobyte of words.
void placeTextures(const uint8_t* file, Target& target) {
    const scene::Header& header = *reinterpret_cast<const scene::Header*>(file);
    const scene::Texture* const textures = reinterpret_cast<const scene::Texture*>(file + header.textures.at);
    const int colorPages = ((int)header.textures.count + 7) / 8;  // of 8 palettes
    int page = FIRST_TEXTURE_PAGE + colorPages;
    static uint32_t colors[256] __attribute__((aligned(64)));
    for (uint32_t i = 0; i < header.textures.count; i++) {
        const scene::Texture& texture = textures[i];
        const int pages = texture.size == 64 ? 1 : 2, size = texture.size == 64 ? 6 : 7;
        if (page + pages > PAGES) stop("The scene's %d textures don't fit.\n", (int)header.textures.count);
        const uint32_t* const from = reinterpret_cast<const uint32_t*>(file + texture.colorsAt);
        for (int k = 0; k < 256; k++) {
            const uint32_t rgb = from[k];
            const uint32_t alpha = texture.opaque != 0 || rgb != 0 ? 0x80000000 : 0;
            colors[(k & ~0x18) | (k & 8) << 1 | (k & 16) >> 1] = (rgb >> 16 & 0xFF) | (rgb & 0xFF00) | (rgb & 0xFF) << 16 | alpha;  // the chip has them in this order
        }
        const int colorWords = FIRST_TEXTURE_PAGE * 2048 + (int)i * 256;
        upload(colors, 16, 16, GS_PSM_32, colorWords, 64);
        upload(file + texture.placesAt, (int)texture.size, (int)texture.size, GS_PSM_8, page * 2048, 128);
        target.textures.push_back((uint64_t)(page * 32) | (uint64_t)2 << 14 | (uint64_t)GS_PSM_8 << 20 | (uint64_t)size << 26 | (uint64_t)size << 30 | (uint64_t)1 << 34 |
                                  (uint64_t)(colorWords / 64) << 37 | (uint64_t)1 << 61);
        page += pages;
    }
}

// ---- text ----------------------------------------------------------------------------------

class Text {
public:
    void clear() {
        used_ = 0;
        const int left = 2048 - Target::WIDTH / 2, top = 2048 - Target::HEIGHT / 2;
        put(6 | 1 << 6, 0);  // the scene darker behind it
        put(0x60000000, 1);
        put((uint64_t)(left * 16) | (uint64_t)(top * 16) << 16, 5);
        put((uint64_t)((left + Target::WIDTH) * 16) | (uint64_t)((top + Target::HEIGHT) * 16) << 16, 5);
        put(6, 0);
    }
    void add(int column, int line, const char* text) {
        put(0x80FFFFFF, 1);  // RGBAQ
        for (int i = 0; text[i] != 0; i++) letter(16 + (column + i) * 8, 16 + line * 16, (uint8_t)text[i]);
    }
    void draw(int picturePage) {
        if (used_ == 0) return;
        uint64_t (*to)[2] = words_;
        const int first = 9;
        const uint64_t registers[first][2] = {
            {(uint64_t)picturePage | (uint64_t)(Target::WIDTH / 64) << 16, 0x4C},
            {(uint64_t)(Target::WIDTH - 1) << 16 | (uint64_t)(Target::HEIGHT - 1) << 48, 0x40},
            {1u << 16 | 1u << 17, 0x47},  // in front of everything
            {(uint64_t)PICTURE_PAGES * 2 | 1u << 24 | (uint64_t)1 << 32, 0x4E},
            {(uint64_t)((2048 - Target::WIDTH / 2) * 16) | (uint64_t)((2048 - Target::HEIGHT / 2) * 16) << 32, 0x18},
            {1, 0x1A},
            {0x44, 0x42},
            {0, 0x49},
            {6, 0},  // rectangles
        };
        to[0][0] = (uint64_t)(used_ + first) | 0x8000 | (uint64_t)1 << 60;
        to[0][1] = 0xE;
        std::memcpy(to + 1, registers, sizeof registers);
        FlushCache(0);
        dma_channel_send_normal(DMA_CHANNEL_GIF, words_, 1 + first + used_, 0, 0);
        dma_channel_wait(DMA_CHANNEL_GIF, 0);
    }

private:
    static const int MOST = 30000;
    static uint64_t words_[MOST + 10][2];
    int used_ = 0;

    void put(uint64_t value, uint64_t number) {
        if (used_ >= MOST) return;
        words_[10 + used_][0] = value;
        words_[10 + used_++][1] = number;
    }
    void letter(int x, int y, uint8_t which) {
        const int left = 2048 - Target::WIDTH / 2, top = 2048 - Target::HEIGHT / 2;
        for (int row = 0; row < 8; row++) {
            const int bits = msx[which * 8 + row];
            for (int from = 0; from < 8; from++) {
                if ((bits & 0x80 >> from) == 0) continue;
                int to = from + 1;
                while (to < 8 && (bits & 0x80 >> to) != 0) to++;
                put((uint64_t)((left + x + from) * 16) | (uint64_t)((top + y + row * 2) * 16) << 16, 5);
                put((uint64_t)((left + x + to) * 16) | (uint64_t)((top + y + row * 2 + 2) * 16) << 16, 5);
                from = to;
            }
        }
    }
};
uint64_t Text::words_[Text::MOST + 10][2] __attribute__((aligned(64)));

// ---- measuring -----------------------------------------------------------------------------

class Test {
public:
    explicit Test(const uint8_t* file) : file_(file) {}

    void run() {
        Target target;
        target.depthPage = PICTURE_PAGES * 2;
        placeTextures(file_, target);
        const auto place = [](const uint32_t* program) { return (int)((const uint8_t*)program - (const uint8_t*)VuPrograms) / 8; };
        Room kept = makeRoom(KEPT);
        Room rooms[2] = {makeRoom(ROOM), makeRoom(ROOM)};
        Frame frame(file_, {place(VuShared), place(VuPlain), place(VuTextured), place(VuCopied)}, target, kept);
        if (!frame.isValid()) stop("The scene can't be used, or it is too large.\n");

        rooms_ = rooms;
        text_.clear();

        // The first town stopped in the middle of a picture. What helps?
        Frame::Choice all, waiting, unseen, moving, uncut;
        waiting.waits = true;
        unseen.fills = false;
        moving.onlyMoving = true;
        uncut.cutsOff = false;
        line("ONE SCENE OF THE GAME, %d X %d  PREP    DRAW MS", Target::WIDTH, Target::HEIGHT);
        const bool asBefore = attempt(frame, "1 AS BEFORE", all, BUSY);  // with what the program before this one left behind
        restart(target, true);
        const bool afterReset = attempt(frame, "2 AFTER A RESET", all, BUSY);
        if (!afterReset) restart(target, true);
        const bool gentle = attempt(frame, "3 ASKED LESS OFTEN", all, GENTLE);
        if (!gentle) restart(target, true);
        const bool waited = attempt(frame, "4 ONE BATCH AT A TIME", waiting, GENTLE);
        if (!waited) restart(target, true);
        // The rest goes the first way that works
        const Waiting way = gentle || waited ? GENTLE : BUSY;
        const bool isSafe = asBefore || afterReset || gentle || waited, slow = !gentle && waited;
        unseen.waits = moving.waits = uncut.waits = slow;
        if (isSafe) {
            if (!attempt(frame, "5 WITHOUT FILLING", unseen, way)) restart(target, true);
            if (!attempt(frame, "6 ONLY WHAT MOVES", moving, way)) restart(target, true);
            if (!attempt(frame, "7 NOTHING CUT OFF", uncut, way)) restart(target, true);
        }
        loadPrograms(false);
        attempt(frame, "8 VECTOR UNIT ALONE", all, NO_CHIP);
        restart(target, true);

        ps2::Poses poses(file_);
        poses.run();  // the first one doesn't count
        const uint32_t startPoses = cpu_ticks();
        for (int i = 0; i < POSE_ROUNDS; i++) poses.run();
        const uint32_t posing = (cpu_ticks() - startPoses) / POSE_ROUNDS;
        poses.runByParts();
        const uint32_t startParts = cpu_ticks();
        for (int i = 0; i < POSE_ROUNDS; i++) poses.runByParts();
        const uint32_t byParts = (cpu_ticks() - startParts) / POSE_ROUNDS;
        const ps2::Poses::Difference difference = poses.difference();
        make(frame, rooms[0], all);
        const Frame::Counts counts = frame.counts;
        line("%d MODELS, %d MOVE, %d CUT OFF, %d BATCHES", counts.placements, counts.moving, counts.near, counts.batches);
        line("%d TRIANGLES, %d MOVE, %d CORNERS WRITTEN", counts.triangles, counts.movingTriangles, counts.corners);
        line("CUT OFF: %d TRIANGLES, %d LEFT OUT", counts.turned, counts.leftOut);
        line("%d POSES %s MS, %d CORNERS, %d WRONG", poses.count(), inMs(posing), poses.vertices, poses.wrong());
        line("  BY PARTS %s MS, %d ELSEWHERE, BY %d AT MOST", inMs(byParts), difference.other, difference.most);
        line("KEPT AT %06X, FRAMES AT %06X AND %06X", (unsigned)kept.addressOf(kept.start()), (unsigned)rooms[0].addressOf(rooms[0].start()), (unsigned)rooms[1].addressOf(rooms[1].start()));
        forGood(frame, isSafe ? (slow ? &waiting : &all) : nullptr, way);
    }

private:
    static const int FRAMES = 100, POSE_ROUNDS = 20;
    static const size_t KEPT = 5 << 20, ROOM = 4 << 20;
    const uint8_t* const file_;
    Text text_;
    Room* rooms_ = nullptr;
    int lines_ = 0, page_ = 0;

    static Room makeRoom(size_t bytes) {
        void* const memory = memalign(64, bytes);
        if (memory == nullptr) stop("There isn't enough memory.\n");
        return Room(memory, addressOf(memory), bytes);
    }

    static const char* inMs(uint32_t ticks) {
        static char all[8][16];
        static int next = 0;
        char* const to = all[next++ & 7];
        const int tenths = (int)((uint64_t)ticks * 10000 / TICKS_PER_SECOND);
        std::snprintf(to, sizeof all[0], "%4d.%d", tenths / 10, tenths % 10);
        return to;
    }

    void line(const char* format, ...) __attribute__((format(printf, 2, 3))) {
        char all[64];
        va_list rest;
        va_start(rest, format);
        std::vsnprintf(all, sizeof all, format, rest);
        va_end(rest);
        text_.add(0, lines_++, all);
    }

    uint32_t make(Frame& frame, Room& room, Frame::Choice choice) {
        choice.picturePage = page_ * PICTURE_PAGES;
        room.clear();
        const uint32_t chain = frame.make(room, choice);
        if (chain == 0) stop("The scene needs too much memory for a frame.\n");
        return chain;
    }

    void show() {  // what was drawn, and goes on with the other picture
        graph_set_framebuffer_filtered(page_ * PICTURE_PAGES * 2048, Target::WIDTH, GS_PSM_32, 0, 0);
        page_ ^= 1;
    }

    void restart(Target& target, bool sends) {
        startAnew();
        loadPrograms(sends);
        target.textures.clear();
        placeTextures(file_, target);  // to the same places: Frame has them already
    }

    // Some frames, each made and then drawn, and a line about them. The first one doesn't count.
    bool attempt(Frame& frame, const char* name, const Frame::Choice& choice, Waiting waiting) {
        uint32_t making = 0, drawing = 0;
        for (int i = 0; i <= FRAMES; i++) {
            Room& room = rooms_[i & 1];
            const uint32_t start = cpu_ticks();
            const uint32_t chain = make(frame, room, choice);
            const uint32_t made = cpu_ticks();
            send(chain);
            Stall stall;
            if (!waitForChip(waiting, stall)) {
                const bool isFrames = stall.next >= chain && stall.next < chain + room.used();
                line("%-24sSTOPPED, FRAME %d AT %s%X", name, i, isFrames ? "+" : "", (unsigned)(isFrames ? stall.next - chain : stall.next));
                line("  V %08X D %08X G %08X C %08X U %X", (unsigned)stall.input, (unsigned)stall.channel, (unsigned)stall.toChip, (unsigned)stall.chip, (unsigned)stall.unit);
                line("  T %08X %08X %08X %08X N %X", (unsigned)stall.tag[0], (unsigned)stall.tag[1], (unsigned)stall.tag[2], (unsigned)stall.tag[3], (unsigned)stall.left);
                return false;
            }
            const uint32_t drawn = cpu_ticks();
            show();
            if (i == 0) continue;
            making += (made - start) / FRAMES;
            drawing += (drawn - made) / FRAMES;
        }
        line("%-32s%s  %s", name, inMs(making), inMs(drawing));
        return true;
    }

    // The scene and the results, in step with the television. Without a way to draw the scene only the results.
    void forGood(Frame& frame, const Frame::Choice* choice, Waiting waiting) {
        for (;;) {
            Stall stall;
            if (choice != nullptr) {
                send(make(frame, rooms_[0], *choice));
                if (!waitForChip(waiting, stall)) {
                    startAnew();
                    loadPrograms(true);
                    choice = nullptr;
                }
            }
            text_.draw(page_ * PICTURE_PAGES);
            graph_wait_vsync();
            show();
        }
    }
};

} // namespace

int main() {
    dma_channel_initialize(DMA_CHANNEL_GIF, nullptr, 0);
    dma_channel_initialize(DMA_CHANNEL_VIF1, nullptr, 0);
    graph_initialize(0, Target::WIDTH, Target::HEIGHT, GS_PSM_32, 0, 0);
    loadPrograms(true);
    static Test test(sceneFile);
    test.run();
}
