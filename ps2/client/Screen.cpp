#include "Screen.h"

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

    virtual void send(const uint64_t* words, int count) override { chain::direct(words, count); }
    virtual void drawScene(int x, int y, int width, int height) override {
        if (live.isDrawn) return;  // it is in the chain
        painter.fill({0, 0, client_.raster.width, client_.raster.height}, x, y, width, height, 0);
        painter.flush();
    }
    virtual int picturePage() override { return live.page; }
    virtual void finish() override {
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
