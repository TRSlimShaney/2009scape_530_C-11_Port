#include "Screen.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <memory>

#include "Chain.h"
#include "Live.h"
#include "client/Client.h"
#include "graphics/ChipPainter.h"
#include "graphics/SoftwareRaster.h"

using namespace rt4;

namespace screen {

namespace {

class Screen : public ChipPainter::Chip {
public:
    explicit Screen(Client& client) : painter(*this, chain::WIDTH, chain::HEIGHT, ChipPainter::Places{chain::ATLAS, chain::MAP}), live(client, painter), client_(client) {}

    ChipPainter painter;
    Live live;
    int shown = 0;
    bool isFilled = false;
    bool isMade = false;  // by the chip, since the last one that isn't

    virtual void send(const uint64_t* words, int count) override { chain::direct(words, count); }
    virtual void drawScene(int x, int y, int width, int height) override {
        if (live.isDrawn) return;  // it is in the chain
        painter.fill({0, 0, client_.raster.width, client_.raster.height}, x, y, width, height, 0);
        painter.flush();
    }
    virtual int picturePage() override { return live.page; }
    virtual void finish() override {
        isMade = true;
        isFilled = false;
        chain::finish(live.page);
        live.pictureDone();
        shown = live.page;
        live.page = chain::PICTURE - live.page;
    }

private:
    Client& client_;
};

Screen* s_screen = nullptr;

} // namespace

void start(Client& client, const char* programs) {
    chain::start(client, programs);
    s_screen = new Screen(client);
}

ChipPainter& painter() { return s_screen->painter; }
Live& scene() { return s_screen->live; }

#ifdef _EE
// What the loop in showPlain does, for eight pixels at a time. Returns how many it did. "to" has to be at a multiple of 16.
static int narrowRow(const int* from, uint16_t* to, int width) {
    typedef int All __attribute__((mode(TI)));
    All red, green, blue;
    __asm__("pcpyld %0, %1, %1" : "=r"(red) : "r"(0x0000001F0000001FULL));
    __asm__("pcpyld %0, %1, %1" : "=r"(green) : "r"(0x000003E0000003E0ULL));
    __asm__("pcpyld %0, %1, %1" : "=r"(blue) : "r"(0x00007C0000007C00ULL));
    const int eights = width / 8;
    const uint8_t* at = reinterpret_cast<const uint8_t*>(reinterpret_cast<uintptr_t>(from) & ~(uintptr_t)15);
    __asm__ volatile("mtsab %0, 0" : : "r"(reinterpret_cast<uintptr_t>(from) & 15));
    for (int i = 0; i < eights; i++, at += 32, to += 8) {
        __asm__ volatile(
            "lq $8, 0(%0)\n\tlq $9, 16(%0)\n\tlq $10, 32(%0)\n\tpref 0, 256(%0)\n\t"
            "qfsrv $8, $9, $8\n\tqfsrv $9, $10, $9\n\t"
            "psrlw $11, $8, 19\n\tpsrlw $12, $8, 6\n\tpsllw $13, $8, 7\n\t"
            "pand $11, $11, %2\n\tpand $12, $12, %3\n\tpand $13, $13, %4\n\t"
            "por $11, $11, $12\n\tpor $8, $11, $13\n\t"
            "psrlw $11, $9, 19\n\tpsrlw $12, $9, 6\n\tpsllw $13, $9, 7\n\t"
            "pand $11, $11, %2\n\tpand $12, $12, %3\n\tpand $13, $13, %4\n\t"
            "por $11, $11, $12\n\tpor $9, $11, $13\n\t"
            "ppach $8, $9, $8\n\tsq $8, 0(%1)"
            : : "r"(at), "r"(to), "r"(red), "r"(green), "r"(blue) : "$8", "$9", "$10", "$11", "$12", "$13", "memory");
    }
    return eights * 8;
}
#endif

void showPlain(const int* pixels, int width, int height) {
    if (s_screen->isMade) {
        s_screen->isMade = false;
        return;
    }
    // Where the depths are, in 16 bits for each pixel
    enum { ACROSS = 768, DOWN = 512, AT_ONCE = 32, EDGE = 8 };
    width = std::min(width, +ACROSS);
    height = std::min(height, +DOWN);
    alignas(16) static uint64_t packet[(6 + ACROSS * AT_ONCE * 2 / 16) * 2];
    uint64_t* to = packet;
    const auto registers = [&](int count) {
        *to++ = (uint64_t)1 << 60 | 1 << 15 | (uint64_t)count;
        *to++ = 0xE;
    };
    const auto set = [&](uint64_t address, uint64_t value) {
        *to++ = value;
        *to++ = address;
    };
    const auto send = [&] {
        chain::direct(packet, (int)(to - packet) / 2);
        to = packet;
    };
    for (int top = 0; top < height; top += AT_ONCE) {
        const int rows = std::min(height - top, +AT_ONCE);
        registers(4);
        set(0x50, (uint64_t)chain::DEPTHS * 32 << 32 | (uint64_t)ACROSS / 64 << 48 | (uint64_t)2 << 56);
        set(0x51, (uint64_t)top << 48);
        set(0x52, (uint64_t)ACROSS | (uint64_t)rows << 32);
        set(0x53, 0);
        *to++ = (uint64_t)2 << 58 | 1 << 15 | (uint64_t)(ACROSS * rows * 2 / 16);
        *to++ = 0;
        uint16_t* place = reinterpret_cast<uint16_t*>(to);
        for (int y = top; y < top + rows; y++, place += ACROSS) {
            const int* const from = pixels + y * width;
            int x = 0;
#ifdef _EE
            x = narrowRow(from, place, width);
#endif
            for (; x < width; x++) place[x] = (uint16_t)((from[x] >> 19 & 0x1F) | (from[x] >> 6 & 0x3E0) | (from[x] << 7 & 0x7C00));
            for (int x = width; x < ACROSS; x++) place[x] = 0;
        }
        to += ACROSS * rows / 4;
        send();
    }
    registers(20);
    set(0x3F, 0);
    set(0x1A, 1);
    set(0x4C, (uint64_t)s_screen->live.page | (uint64_t)chain::WIDTH / 64 << 16);
    set(0x4E, (uint64_t)chain::DEPTHS | 1u << 24 | (uint64_t)1 << 32);  // no depths are written
    set(0x47, 0x30000);
    set(0x18, 0);
    set(0x40, (uint64_t)(chain::WIDTH - 1) << 16 | (uint64_t)(chain::HEIGHT - 1) << 48);
    set(0x45, 0);
    set(0x08, 5);
    set(0x14, 1 | 1 << 5 | 1 << 6);
    set(0x06, (uint64_t)chain::DEPTHS * 32 | (uint64_t)ACROSS / 64 << 14 | (uint64_t)2 << 20 | (uint64_t)10 << 26 | (uint64_t)9 << 30 | (uint64_t)1 << 35);
    set(0x01, (uint64_t)0x80 << 24);
    set(0x00, 6);  // black
    set(0x05, 0);
    set(0x05, (uint64_t)chain::WIDTH * 16 | (uint64_t)chain::HEIGHT * 16 << 16);
    set(0x00, 6 | 1 << 4 | 1 << 8);
    set(0x03, 0);
    set(0x05, (uint64_t)EDGE * 16 | (uint64_t)EDGE * 16 << 16);
    set(0x03, (uint64_t)width * 16 | (uint64_t)height * 16 << 16);
    set(0x05, (uint64_t)(chain::WIDTH - EDGE) * 16 | (uint64_t)(chain::HEIGHT - EDGE) * 16 << 16);
    send();
    s_screen->finish();
    s_screen->isMade = false;
}

void fill(const platform::Window::Box& area, int width, int height, int rgb) {
    enum { EDGE = 8 };
    // In whole pixels of the chip, and at least one: letters are made of single ones of the client's, which are smaller
    const int left = EDGE + area.x * (chain::WIDTH - 2 * EDGE) / width, top = EDGE + area.y * (chain::HEIGHT - 2 * EDGE) / height;
    const int right = std::max(left + 1, EDGE + (area.x + area.width) * (chain::WIDTH - 2 * EDGE) / width), bottom = std::max(top + 1, EDGE + (area.y + area.height) * (chain::HEIGHT - 2 * EDGE) / height);
    const uint64_t packet[] = {
        (uint64_t)1 << 60 | 1 << 15 | 10, 0xE,
        (uint64_t)s_screen->shown | (uint64_t)chain::WIDTH / 64 << 16, 0x4C,
        (uint64_t)chain::DEPTHS | 1u << 24 | (uint64_t)1 << 32, 0x4E,
        0x30000, 0x47,
        0, 0x18,
        (uint64_t)(chain::WIDTH - 1) << 16 | (uint64_t)(chain::HEIGHT - 1) << 48, 0x40,
        1, 0x1A,
        6, 0x00,
        (uint64_t)0x80 << 24 | (uint64_t)((rgb & 0xFF) << 16 | (rgb & 0xFF00) | (rgb >> 16 & 0xFF)), 0x01,
        (uint64_t)left * 16 | (uint64_t)top * 16 << 16, 0x05,
        (uint64_t)right * 16 | (uint64_t)bottom * 16 << 16, 0x05,
    };
    chain::direct(packet, 11);
    s_screen->isFilled = true;
}

void sendFills() {
    if (s_screen->isFilled) chain::send();
    s_screen->isFilled = false;
}

bool save(const char* path) {
    std::FILE* const to = std::fopen(path, "wb");
    if (to == nullptr) return false;
    std::fprintf(to, "P6\n%d %d\n255\n", (int)chain::WIDTH, (int)chain::HEIGHT);
    for (int y = 0; y < chain::HEIGHT; y++) {
        for (int x = 0; x < chain::WIDTH; x++) {
            const int c = chain::pixel(s_screen->shown, x, y);
            const uint8_t bytes[3] = {(uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c};
            std::fwrite(bytes, 1, 3, to);
        }
    }
    std::fclose(to);
    return true;
}

} // namespace screen
