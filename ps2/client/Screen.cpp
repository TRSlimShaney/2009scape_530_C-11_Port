#include "Screen.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "client/Client.h"
#include "core/Owned.h"
#include "graphics/ChipPainter.h"
#include "graphics/ChipScreen.h"
#include "graphics/SoftwareRaster.h"

#ifdef _EE
#include <dma.h>
#include <graph.h>
#include <gs_psm.h>
#include <kernel.h>
#endif

using namespace rt4;

namespace screen {

bool hasScene = false;
uint32_t words = 0, most = 0;

#ifdef _EE

namespace {

// Two pictures of 112 pages, then the atlas and the map
enum { PICTURE = 112, ATLAS = 2 * PICTURE, MAP = ATLAS + PICTURE, ROOM = 2048 };

class Screen : public ChipPainter::Chip {
public:
    explicit Screen(Client& client) : painter(*this, WIDTH, HEIGHT, ChipPainter::Places{ATLAS, MAP}), client_(client) {}

    ChipPainter painter;

    virtual void send(const uint64_t* from, int count) override {
        if (!s_isOn) return;
        uint64_t* const to = rooms_[room_];
        room_ ^= 1;
        std::memcpy(to, from, (size_t)count * 16);
        SyncDCache(to, to + count * 2);
        dma_channel_wait(DMA_CHANNEL_GIF, 0);
        dma_channel_send_normal(DMA_CHANNEL_GIF, to, count, 0, 0);
        words += (uint32_t)count;
        now_ += (uint32_t)count;
    }

    virtual void drawScene(int x, int y, int width, int height) override {
        if (!hasScene) {
            painter.fill({0, 0, client_.raster.width, client_.raster.height}, x, y, width, height, 0);
            return;
        }
        // Line by line, as large as the television shows it
        const SoftwareRaster& from = client_.raster;
        static uint64_t line[(6 + 1 + WIDTH / 4) * 2];
        for (int row = 0; row < HEIGHT; row++) {
            const uint64_t registers[][2] = {{(uint64_t)4 << 60 | 1 << 15 | 4, 0xEEEE}, {(uint64_t)(picturePage() * 32) << 32 | (uint64_t)(WIDTH / 64) << 48, 0x50}, {(uint64_t)row << 48, 0x51}, {(uint64_t)WIDTH | (uint64_t)1 << 32, 0x52}, {0, 0x53}};
            uint64_t* to = line;
            std::memcpy(to, registers, sizeof registers);
            to[0] = (uint64_t)1 << 60 | 1 << 15 | 4;
            to[1] = 0xE;
            to += 10;
            *to++ = (uint64_t)2 << 58 | 1 << 15 | WIDTH / 4;
            *to++ = 0;
            uint32_t* pixels = reinterpret_cast<uint32_t*>(to);
            const int* const colors = from.pixels.data() + row * from.height / HEIGHT * from.width;
            for (int i = 0; i < WIDTH; i++) {
                const int color = colors[i * from.width / WIDTH];
                pixels[i] = (uint32_t)((color >> 16 & 0xFF) | (color & 0xFF00) | (color & 0xFF) << 16);
            }
            send(line, 6 + WIDTH / 4);
        }
    }

    virtual int picturePage() override { return page_; }

    virtual void finish() override {
        most = std::max(most, now_);
        now_ = 0;
        if (!s_isOn) return;
        dma_channel_wait(DMA_CHANNEL_GIF, 0);
        graph_set_framebuffer_filtered(page_ * 2048, WIDTH, GS_PSM_32, 0, 0);
        page_ = PICTURE - page_;
    }

    bool s_isOn = false;

private:
    Client& client_;
    int page_ = 0, room_ = 0;
    uint32_t now_ = 0;
    uint64_t rooms_[2][ROOM * 2] __attribute__((aligned(64)));
};

Screen* s_screen = nullptr;

} // namespace

ChipPainter& start(Client& client) {
    alignas(64) static uint8_t room[sizeof(Screen)];
    s_screen = new (room) Screen(client);
    return s_screen->painter;
}

void turnOn() {
    if (s_screen->s_isOn) return;
    graph_initialize(0, WIDTH, HEIGHT, GS_PSM_32, 0, 0);
    dma_channel_initialize(DMA_CHANNEL_GIF, nullptr, 0);
    dma_channel_fast_waits(DMA_CHANNEL_GIF);
    s_screen->s_isOn = true;
}

bool save(const char*) { return false; }

#else

namespace {
Owned<ChipScreen> s_screen;
}

ChipPainter& start(Client& client) {
    s_screen = makeOwned<ChipScreen>(client, (int)WIDTH, (int)HEIGHT);
    return s_screen->painter;
}

void turnOn() {}

bool save(const char* path) {
    std::FILE* const to = std::fopen(path, "wb");
    if (to == nullptr) return false;
    std::fprintf(to, "P6\n%d %d\n255\n", (int)WIDTH, (int)HEIGHT);
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            const int c = s_screen->pixel(x, y);
            const uint8_t bytes[3] = {(uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c};
            std::fwrite(bytes, 1, 3, to);
        }
    }
    std::fclose(to);
    return true;
}

#endif

} // namespace screen
