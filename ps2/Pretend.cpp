// Stands for a PlayStation 2 on a PC, as far as the test program needs one: follows the chain that Frame makes, runs the
// programs of vu1.vsm as they were assembled, and fills the triangles that come out of them. It shows whether the picture is
// right, and counts how long the vector unit works. What it can't tell is how long the rest takes on a real one.
//
//   pretend <scene.rt4s> <vu1.o> <picture.ppm> [moving|waits]
//
// Anything a real one would trip over, as far as it is known here, stops it with a message.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "Frame.h"
#include "Hardware.h"
#include "Poses.h"

namespace {

using namespace hardware;

std::vector<uint8_t> read(const char* path) {
    std::FILE* const file = std::fopen(path, "rb");
    if (file == nullptr) fail(path);
    std::vector<uint8_t> all;
    uint8_t part[65536];
    for (size_t count; (count = std::fread(part, 1, sizeof part, file)) != 0;) all.insert(all.end(), part, part + count);
    std::fclose(file);
    return all;
}

// ---- the graphics chip ---------------------------------------------------------------------

class Chip : public Output {
public:
    static const int WIDTH = ps2::Target::WIDTH, HEIGHT = ps2::Target::HEIGHT;
    std::vector<uint32_t> picture = std::vector<uint32_t>(WIDTH * HEIGHT), depths = std::vector<uint32_t>(WIDTH * HEIGHT);
    std::vector<const scene::Texture*> textures;
    const uint8_t* file = nullptr;
    long long pixels = 0, triangles = 0, notDrawn = 0;
    bool isFinished = false;
    virtual void direct(const uint32_t*, int) override { fail("only the client sends something past the unit"); }

    // What a program sends, from this place of its memory to the end that it has itself
    virtual void take(const Quad* memory, int at) override {
        for (;;) {
            const Quad& tag = memory[at++ & 1023];
            taken++;
            const int loops = tag.u[0] & 0x7FFF, format = tag.u[1] >> 26 & 3;
            int perLoop = tag.u[1] >> 28;
            if (perLoop == 0) perLoop = 16;
            if (format != 0) fail("a format that isn't used here", format);
            if ((tag.u[1] >> 14 & 1) != 0 && loops != 0) set(0, tag.u[1] >> 15 & 0x7FF);
            for (int i = 0; i < loops * perLoop; i++) {
                const Quad& data = memory[at++ & 1023];
                taken++;
                switch (tag.u[2] >> i % perLoop * 4 & 0xF) {
                    case 1: color_ = {{0}}; for (int k = 0; k < 4; k++) color_.i[k] = data.i[k] & 0xFF; break;
                    case 2: s_ = data.f[0]; t_ = data.f[1]; q_ = data.f[2]; break;
                    case 4: corner(data.u[0] & 0xFFFF, data.u[1] & 0xFFFF, data.u[2] >> 4 & 0xFFFFFF, (data.u[3] >> 15 & 1) != 0); break;
                    case 0xE: set(data.u[2] & 0xFF, (uint64_t)data.u[1] << 32 | data.u[0]); break;
                    default: fail("a register that isn't used here", tag.u[2]);
                }
            }
            if ((tag.u[0] & 0x8000) != 0) return;
            if (taken > 100000000) fail("no end");
        }
    }

private:
    struct Corner {
        float x, y, s, t, q;
        uint32_t z;
        int color[4];
    };
    uint64_t registers_[256] = {};
    Quad color_ = {{0}};
    float s_ = 0, t_ = 0, q_ = 1;
    std::vector<Corner> waiting_;

    void set(int number, uint64_t value) {
        registers_[number] = value;
        if (number == 0) waiting_.clear();
        if (number == 1) for (int k = 0; k < 4; k++) color_.i[k] = (int)(value >> k * 8 & 0xFF);
        if (number == 5) corner((uint32_t)value & 0xFFFF, (uint32_t)(value >> 16) & 0xFFFF, (uint32_t)(value >> 32), false);
        if (number == 0x61) isFinished = true;
    }

    void corner(uint32_t x, uint32_t y, uint32_t z, bool isSkipped) {
        const float left = (float)(registers_[0x18] & 0xFFFF) / 16, top = (float)(registers_[0x18] >> 32 & 0xFFFF) / 16;
        if (registers_[0x1A] != 1) fail("nobody said where the kind of triangles is set");
        waiting_.push_back({(float)x / 16 - left, (float)y / 16 - top, s_, t_, q_, z, {color_.i[0], color_.i[1], color_.i[2], color_.i[3]}});
        const int kind = registers_[0] & 7;
        if (waiting_.size() < (kind == 6 ? 2u : 3u)) return;
        if (isSkipped) notDrawn++;
        else if (kind == 6) sprite();
        else if (kind == 3) triangle();
        else fail("a kind that isn't used here", kind);
        waiting_.clear();
    }

    void sprite() {
        const int toX = (int)(registers_[0x40] >> 16 & 0x7FF), toY = (int)(registers_[0x40] >> 48 & 0x7FF);
        for (int y = (int)waiting_[0].y; y < std::min((int)waiting_[1].y, toY + 1); y++) {
            for (int x = (int)waiting_[0].x; x < std::min((int)waiting_[1].x, toX + 1); x++) {
                picture[(size_t)(y * WIDTH + x)] = 0;
                depths[(size_t)(y * WIDTH + x)] = waiting_[1].z;
            }
        }
    }

    void triangle() {
        triangles++;
        const Corner &a = waiting_[0], &b = waiting_[1], &c = waiting_[2];
        const double area = ((double)b.x - a.x) * ((double)c.y - a.y) - ((double)c.x - a.x) * ((double)b.y - a.y);
        if (area == 0) return;
        const int toX = (int)(registers_[0x40] >> 16 & 0x7FF), toY = (int)(registers_[0x40] >> 48 & 0x7FF);
        const bool isTextured = (registers_[0] >> 4 & 1) != 0, isBlended = (registers_[0] >> 6 & 1) != 0, leavesDepth = (registers_[0x4E] >> 32 & 1) == 0;
        const scene::Texture* texture = nullptr;
        if (isTextured) {
            const size_t number = (size_t)(registers_[6] & 0x3FFF);
            if (number >= textures.size()) fail("no such texture", (long long)number);
            texture = textures[number];
        }
        const int fromY = std::max((int)std::ceil(std::min({a.y, b.y, c.y})), 0), endY = std::min((int)std::ceil(std::max({a.y, b.y, c.y})), toY + 1);
        const int fromX = std::max((int)std::ceil(std::min({a.x, b.x, c.x})), 0), endX = std::min((int)std::ceil(std::max({a.x, b.x, c.x})), toX + 1);
        for (int y = fromY; y < endY; y++) {
            double left = 1e9, right = -1e9;
            for (int i = 0; i < 3; i++) {
                const Corner *from = &waiting_[(size_t)i], *to = &waiting_[(size_t)(i + 1) % 3];
                if (from->y > to->y) std::swap(from, to);
                if (y < from->y || y >= to->y) continue;
                const double x = from->x + ((double)to->x - from->x) * (y - from->y) / ((double)to->y - from->y);
                left = std::min(left, x);
                right = std::max(right, x);
            }
            for (int x = std::max((int)std::ceil(left), fromX); x < std::min((int)std::ceil(std::min(right, 1e6)), endX); x++) {
                const double ofB = ((x - a.x) * ((double)c.y - a.y) - ((double)c.x - a.x) * (y - a.y)) / area, ofC = (((double)b.x - a.x) * (y - a.y) - (x - a.x) * ((double)b.y - a.y)) / area;
                const auto mix = [&](double p, double q, double r) { return p + (q - p) * ofB + (r - p) * ofC; };
                const size_t at = (size_t)(y * WIDTH + x);
                const uint32_t depth = (uint32_t)std::min(std::max(mix(a.z, b.z, c.z), 0.0), 16777215.0);
                if (depth < depths[at]) continue;
                int color[4];
                for (int k = 0; k < 4; k++) color[k] = std::min(std::max((int)mix(a.color[k], b.color[k], c.color[k]), 0), 255);
                if (texture != nullptr) {
                    const double q = mix(a.q, b.q, c.q);
                    const int size = (int)texture->size;
                    const int u = (int)std::floor(mix(a.s, b.s, c.s) / q * size) & (size - 1), v = (int)std::floor(mix(a.t, b.t, c.t) / q * size) & (size - 1);
                    const int number = file[texture->placesAt + (uint32_t)(v * size + u)];
                    uint32_t rgb;
                    std::memcpy(&rgb, file + texture->colorsAt + number * 4, 4);
                    const int alpha = texture->opaque || rgb != 0 ? 128 : 0;
                    for (int k = 0; k < 3; k++) color[k] = std::min((int)(rgb >> (16 - k * 8) & 0xFF) * color[k] >> 7, 255);
                    color[3] = std::min(alpha * color[3] >> 7, 255);
                }
                if (color[3] == 0) continue;
                if (isBlended) for (int k = 0; k < 3; k++) color[k] = std::min(std::max(((color[k] - (int)(picture[at] >> k * 8 & 0xFF)) * color[3] >> 7) + (int)(picture[at] >> k * 8 & 0xFF), 0), 255);
                picture[at] = (uint32_t)(color[0] | color[1] << 8 | color[2] << 16);
                if (leavesDepth) depths[at] = depth;
                pixels++;
            }
        }
    }
};

void* aligned(std::vector<uint8_t>& memory) { return memory.data() + (64 - (reinterpret_cast<uintptr_t>(memory.data()) & 63)) % 64; }

} // namespace

int main(int argc, char** argv) {
    if (argc < 4) fail("pretend <scene.rt4s> <vu1.o> <picture.ppm> [moving]");
    std::vector<uint8_t> loaded = read(argv[1]), file(loaded.size() + 64);
    uint8_t* const scene = static_cast<uint8_t*>(aligned(file));
    std::memcpy(scene, loaded.data(), loaded.size());
    const Assembled assembled(read(argv[2]));
    if (assembled.code.size() / 2 > 2048) fail("too much for the unit's program memory");

    Chip chip;
    chip.file = scene;
    const scene::Header& header = *reinterpret_cast<const scene::Header*>(scene);
    ps2::Target target;
    target.depthPage = 448;
    for (uint32_t i = 0; i < header.textures.count; i++) {
        chip.textures.push_back(reinterpret_cast<const scene::Texture*>(scene + header.textures.at) + i);
        target.textures.push_back(i);  // only its number
    }
    const size_t KEPT = 6 << 20, ROOM = 4 << 20;
    std::vector<uint8_t> keptMemory(KEPT + 64), roomMemory(ROOM + 64);
    const uint32_t keptAt = 0x1000000, roomAt = 0x1800000;
    ps2::Room kept(aligned(keptMemory), keptAt, KEPT), room(aligned(roomMemory), roomAt, ROOM);
    ps2::Frame frame(scene, {assembled.program("VuShared"), assembled.program("VuPlain"), assembled.program("VuTextured"), assembled.program("VuCopied")}, target, kept);
    if (!frame.isValid()) fail("the scene can't be used");
    ps2::Frame::Choice choice;
    choice.onlyMoving = argc > 4 && std::strcmp(argv[4], "moving") == 0;
    choice.waits = argc > 4 && !choice.onlyMoving;
    uint32_t at = frame.make(room, choice);
    if (at == 0) fail("not enough room");

    Unit unit(assembled.code, chip);
    Input input(unit, chip);
    const auto from = [&](uint32_t address, int quadwords) {
        const bool isKept = address < roomAt;
        const ps2::Room& where = isKept ? kept : room;
        if ((address & 15) != 0 || address < keptAt || address + (uint32_t)quadwords * 16 > (isKept ? keptAt + kept.used() : roomAt + room.used())) fail("outside of what was made", address);
        const uint32_t* const words = reinterpret_cast<const uint32_t*>(where.at(address));
        return std::vector<uint32_t>(words, words + quadwords * 4);
    };
    follow(at, input, from);
    if (!input.isEmpty() || !chip.isFinished) fail("it never ends");

    const ps2::Frame::Counts& counts = frame.counts;
    std::printf("%d models, %d of them moving, %d turned by the processor; %d triangles to the unit, %d of them move, with %d corners written anew; %d copied, %d batches; the processor cut %d, left out %d\n", counts.placements, counts.moving, counts.near, counts.triangles, counts.movingTriangles, counts.corners, counts.copied, counts.batches, counts.turned, counts.leftOut);
    std::printf("%lld triangles drawn, %lld seen from behind; %lld pixels; %lld KB to the chip; %u textures\n", chip.triangles, chip.notDrawn, chip.pixels, chip.taken * 16 >> 10, header.textures.count);
    std::printf("the unit: %.2f million cycles, %.2f of them waiting; %.1f ms at 294.9 MHz; %lld KB to it, at least %.1f ms\n", (double)unit.cycles / 1e6, (double)(unit.waited) / 1e6, (double)unit.cycles / 294912, input.words * 4 >> 10, (double)input.words * 4 / 2.4e6);
    std::printf("memory: %zu KB kept, %zu KB for the frame\n", kept.used() >> 10, room.used() >> 10);

    ps2::Poses poses(scene);
    if (poses.count() != 0) {
        double best = 1e9;
        for (int i = 0; i < 200; i++) {
            const auto start = std::chrono::steady_clock::now();
            poses.run();
            best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        }
        std::printf("animating: %d poses of %d corners in all, %d changes; %.3f ms on this PC; %d came out wrong\n", poses.count(), poses.vertices, poses.changes, best, poses.wrong());
        if (poses.wrong() != 0) fail("a pose is wrong", poses.wrong());
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < 200; i++) poses.runByParts();
        const double byParts = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / 200;
        const ps2::Poses::Difference difference = poses.difference();
        std::printf("by parts: %.3f ms; %d vertices are elsewhere, %d by more than 1, by %d at most; %d poses can't be done that way\n", byParts, difference.other, difference.more, difference.most, difference.asBefore);
    }

    std::FILE* const to = std::fopen(argv[3], "wb");
    if (to == nullptr) fail(argv[3]);
    std::fprintf(to, "P6 %d %d 255\n", Chip::WIDTH, Chip::HEIGHT);
    for (const uint32_t pixel : chip.picture) std::fwrite(&pixel, 1, 3, to);
    std::fclose(to);
}
