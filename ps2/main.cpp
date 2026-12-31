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
enum : uint32_t { VIF1_CHCR = 0x10009000, VIF1_QWC = 0x10009020, VIF1_TADR = 0x10009030, VIF1_STAT = 0x10003C00, VIF1_FBRST = 0x10003C10, GIF_STAT = 0x10003020, CHIP_CSR = 0x12001000 };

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

void waitForChip() {
    const uint32_t start = cpu_ticks();
    while ((at(CHIP_CSR) & 2) == 0 || (at(VIF1_CHCR) & 0x100) != 0) {
        if (cpu_ticks() - start > 2 * TICKS_PER_SECOND) stop("The picture was not finished.\n\n  VIF1 %08x  DMA %08x at %08x  GIF %08x\n", (unsigned)at(VIF1_STAT), (unsigned)at(VIF1_CHCR), (unsigned)at(VIF1_TADR), (unsigned)at(GIF_STAT));
    }
}

void loadPrograms() {
    const int pairs = (int)((const uint8_t*)VuProgramsEnd - (const uint8_t*)VuPrograms) / 8, most = 256;  // at a time
    uint32_t* const chain = static_cast<uint32_t*>(memalign(64, (size_t)(pairs / 2 + pairs / most + 4) * 16));
    uint32_t* to = chain;
    for (int done = 0; done < pairs; done += most) {
        const int count = pairs - done < most ? pairs - done : most, quadwords = (count + 1) / 2;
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
    while ((at(VIF1_CHCR) & 0x100) != 0) if (cpu_ticks() - start > TICKS_PER_SECOND) stop("The vector unit doesn't take its programs.\n");
    std::free(chain);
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
    void clear() { used_ = 0; }
    void add(int column, int line, const char* text) {
        for (int shade = 1; shade >= 0; shade--) {  // black below it, and then it
            put(shade != 0 ? 0x80000000 : 0x80FFFFFF, 1);  // RGBAQ
            for (int i = 0; text[i] != 0; i++) letter(16 + (column + i) * 8 + shade, 16 + line * 16 + shade, (uint8_t)text[i]);
        }
    }
    void draw(int picturePage) {
        if (used_ == 0) return;
        uint64_t (*to)[2] = words_;
        const int first = 5;
        const uint64_t registers[first][2] = {
            {(uint64_t)picturePage | (uint64_t)(Target::WIDTH / 64) << 16, 0x4C},
            {(uint64_t)(Target::WIDTH - 1) << 16 | (uint64_t)(Target::HEIGHT - 1) << 48, 0x40},
            {1u << 16 | 1u << 17, 0x47},  // in front of everything
            {(uint64_t)PICTURE_PAGES * 2 | 1u << 24 | (uint64_t)1 << 32, 0x4E},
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
    static uint64_t words_[MOST + 6][2];
    int used_ = 0;

    void put(uint64_t value, uint64_t number) {
        if (used_ >= MOST) return;
        words_[6 + used_][0] = value;
        words_[6 + used_++][1] = number;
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
uint64_t Text::words_[Text::MOST + 6][2] __attribute__((aligned(64)));

// ---- measuring -----------------------------------------------------------------------------

struct Times {  // of a frame, in ticks
    uint32_t make = 0, draw = 0;
};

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

        Frame::Choice all, unseen, moving;
        unseen.fills = false;
        moving.onlyMoving = true;
        const Times ofAll = measure(frame, rooms[0], all), ofUnseen = measure(frame, rooms[0], unseen), ofMoving = measure(frame, rooms[0], moving);
        const Frame::Counts figures = frame.counts;
        make(frame, rooms[0], all);
        const Frame::Counts counts = frame.counts;
        const size_t roomUsed = rooms[0].used();

        const uint32_t start = cpu_ticks();
        together(frame, rooms, all, FRAMES, false);
        const uint32_t both = (cpu_ticks() - start) / FRAMES;

        ps2::Poses poses(file_);
        poses.run();  // the first one doesn't count
        const uint32_t startPoses = cpu_ticks();
        for (int i = 0; i < POSE_ROUNDS; i++) poses.run();
        const uint32_t posing = (cpu_ticks() - startPoses) / POSE_ROUNDS;

        line("ONE SCENE OF THE GAME, %d X %d", Target::WIDTH, Target::HEIGHT);
        line("%d MODELS, %d MOVE, %d CUT OFF", counts.placements, counts.moving, counts.near);
        line("%d TRIANGLES, %d OF THEM MOVE", counts.triangles, counts.movingTriangles);
        line("%d CORNERS WRITTEN FOR EACH FRAME", counts.corners);
        line(" ");
        line("PROCESSOR, PREPARING    %s MS", inMs(ofAll.make));
        line("DRAWING IT              %s MS", inMs(ofAll.draw));
        line("  WITHOUT FILLING       %s MS", inMs(ofUnseen.draw));
        line("BOTH AT ONCE            %s MS", inMs(both));
        line("  THAT IS %d FRAMES A SECOND", (int)(TICKS_PER_SECOND / both));
        line(" ");
        line("ONLY WHAT MOVES: %d", figures.moving);
        line("  PREPARING             %s MS", inMs(ofMoving.make));
        line("  DRAWING               %s MS", inMs(ofMoving.draw));
        line(" ");
        line("ANIMATING %d POSES     %s MS", poses.count(), inMs(posing));
        line("  %d CORNERS, %d CHANGES, %d WRONG", poses.vertices, poses.changes, poses.wrong());
        line("MEMORY: %d KB KEPT, %d KB A FRAME", (int)(kept.used() >> 10), (int)(roomUsed >> 10));
        together(frame, rooms, all, 0, true);
    }

private:
    static const int FRAMES = 60, POSE_ROUNDS = 20;
    static const size_t KEPT = 5 << 20, ROOM = 4 << 20;
    const uint8_t* const file_;
    Text text_;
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

    // One after the other. The first frame doesn't count.
    Times measure(Frame& frame, Room& room, const Frame::Choice& choice) {
        Times sum;
        for (int i = 0; i <= FRAMES; i++) {
            const uint32_t start = cpu_ticks();
            const uint32_t chain = make(frame, room, choice);
            const uint32_t made = cpu_ticks();
            send(chain);
            waitForChip();
            const uint32_t drawn = cpu_ticks();
            show();
            if (i == 0) continue;
            sum.make += (made - start) / FRAMES;
            sum.draw += (drawn - made) / FRAMES;
        }
        return sum;
    }

    // The next is made while one is drawn. "frames" 0: for good, and in step with the television.
    void together(Frame& frame, Room (&rooms)[2], const Frame::Choice& choice, int frames, bool hasText) {
        uint32_t chain = make(frame, rooms[0], choice);
        for (int i = 1; frames == 0 || i <= frames; i++) {
            const int drawnPage = page_;
            send(chain);
            page_ ^= 1;
            chain = make(frame, rooms[i & 1], choice);
            page_ = drawnPage;
            waitForChip();
            if (hasText) {
                text_.draw(page_ * PICTURE_PAGES);
                graph_wait_vsync();
            }
            show();
        }
    }
};

} // namespace

int main() {
    dma_channel_initialize(DMA_CHANNEL_GIF, nullptr, 0);
    dma_channel_initialize(DMA_CHANNEL_VIF1, nullptr, 0);
    graph_initialize(0, Target::WIDTH, Target::HEIGHT, GS_PSM_32, 0, 0);
    loadPrograms();
    static Test test(sceneFile);
    test.run();
}
