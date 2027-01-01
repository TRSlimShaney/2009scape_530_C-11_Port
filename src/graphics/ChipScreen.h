// Not in the original: stands for a PlayStation 2's graphics chip on a computer, as far as ChipPainter needs one.
// -Drt4.native shows SD's picture as it makes it. Stops with an error at anything that the painter shouldn't send.
#ifndef RT4_CHIPSCREEN_H
#define RT4_CHIPSCREEN_H

#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "graphics/ChipPainter.h"

namespace rt4 {

class Client;

class ChipScreen : public ChipPainter::Chip {
public:
    ChipScreen(Client& client, int width, int height);

    ChipPainter painter;
    virtual void send(const uint64_t* words, int count) override;
    virtual void drawScene(int x, int y, int width, int height) override;  // from the software renderer's picture

    virtual int picturePage() override { return 0; }
    virtual void finish() override;  // onto the software renderer's picture

    const int width, height;
    int pixel(int x, int y) const { return (int)toRgb(memory_[(size_t)(y * width + x)]); }
    int64_t filled = 0;  // pixels so far

protected:
    Client& client_;
    std::vector<uint32_t> memory_;  // without the chip's own order of what is in a page
    uint64_t registers_[128] = {};
    struct Corner {
        int x, y, u, v;  // in 16ths
    };
    Corner corners_[3];
    int count_ = 0;
    int toSend_ = 0, sent_ = 0;  // pixels of a transfer

    static uint32_t toRgb(uint32_t color) { return (color & 0xFF) << 16 | (color & 0xFF00) | (color >> 16 & 0xFF); }
    virtual void set(int address, uint64_t value);
    virtual void transfer(const uint64_t* words, int count);  // the pixels of an upload
    void put(int x, int y, float u, float v);
    uint32_t texel(int u, int v) const;
    void sprite(const Corner& a, const Corner& b);
    void triangle(const Corner& a, const Corner& b, const Corner& c);
    void line(const Corner& a, const Corner& b);
};

} // namespace rt4

#endif
