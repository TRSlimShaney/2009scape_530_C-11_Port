// The graphics chip on a PC (src/graphics/ChipScreen) with what the scene needs, too: triangles with depths, and textures whose
// pixels are places among 256 colors. It gets all that a real one would get, in the same order.
#ifndef RT4_PS2_CLIENT_SCENECHIP_H
#define RT4_PS2_CLIENT_SCENECHIP_H

#include <map>

#include "graphics/ChipScreen.h"
#include "ps2/Hardware.h"

class SceneChip : public rt4::ChipScreen, public hardware::Output {
public:
    SceneChip(rt4::Client& client, int width, int height) : ChipScreen(client, width, height) {}

    bool isFinished = false;
    virtual void take(const hardware::Quad* memory, int at) override;
    virtual void direct(const uint32_t* words, int quadwords) override;
    int at(int page, int x, int y) const { return (int)toRgb(memory_[(size_t)(page * 2048 + y * width + x)]); }

protected:
    virtual void set(int address, uint64_t value) override;
    virtual void transfer(const uint64_t* words, int count) override;

private:
    struct Vertex {
        float x, y, s, t, q;
        uint32_t z;
        int color[4];
    };
    std::vector<Vertex> waiting_;
    int color_[4] = {};
    float s_ = 0, t_ = 0, q_ = 1;
    std::map<int, std::vector<uint8_t>> uploads_;  // of textures and their colors, by where they are, in 64 words

    int psm() const { return (int)(registers_[0x50] >> 56 & 63); }
    bool isOfTexture() const { return psm() == 0x13 || (registers_[0x52] & 0xFFF) == 16; }
    void vertex(uint32_t x, uint32_t y, uint32_t z, bool isSkipped);
    void fill();
};

#endif
