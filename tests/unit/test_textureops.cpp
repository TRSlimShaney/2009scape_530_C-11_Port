// The texture operations that no texture of the game uses, so that test_assets doesn't reach them.
// Each makes textures from random parameters, compared with what the code made before it was rewritten.
#include <cstdint>
#include <cstdio>
#include <vector>

#include "cache/Js5.h"
#include "core/Buffer.h"
#include "core/Random.h"
#include "graphics/Texture.h"
#include "graphics/TextureProvider.h"
#include "graphics/ops/PictureOps.h"
#include "jvm/Exceptions.h"

namespace rt4 { void clinitAll(); }

using namespace rt4;

namespace {

struct Case {
    const char* name;
    int type;
    int inputs;
    std::vector<int> parameters;  // bytes of each opcode's value: 1, or 2 for a number up to 4 * 4096
    uint64_t expected;
};

const int SHAPES = 100;  // the shapes of a rasterizer: line, curve, rectangle, ellipse,
const int CIRCLE = 4;    // and of the ellipses, circles

struct Writer {
    std::vector<int8_t> bytes;
    void p1(int v) { bytes.push_back((int8_t)v); }
    void p2(int v) { p1(v >> 8); p1(v); }
    void p3(int v) { p1(v >> 16); p2(v); }
};

void shapes(Writer& out, Random& random, int kind) {
    const int count = 1 + random.nextInt(4);
    out.p1(count);
    for (int i = 0; i < count; i++) {
        if (kind == CIRCLE) {
            const int radius = 100 + random.nextInt(random.nextInt(3) == 0 ? 3000 : 1400);
            out.p1(3);
            out.p2(1500 + random.nextInt(1000)), out.p2(1500 + random.nextInt(1000));
            out.p2(radius), out.p2(radius);
            out.p3(random.nextInt(1 << 24)), out.p3(random.nextInt(1 << 24));
            out.p1(1 + random.nextInt(8));
            continue;
        }
        out.p1(kind);
        const int coordinates = kind == 1 ? 8 : 4;
        const bool outside = random.nextInt(8) == 0;
        for (int c = 0; c < coordinates; c++) {
            if (kind == 2) out.p2(c < 2 ? random.nextInt(2000) - (outside ? 1000 : 0) : 2400 + random.nextInt(outside ? 3000 : 1600));
            else if (outside) out.p2(random.nextInt(6000) - 1000);
            else if (kind <= 2) out.p2(300 + random.nextInt(3500));
            else out.p2(c < 2 ? 1500 + random.nextInt(1000) : 100 + random.nextInt(1200));
        }
        if (kind >= 2) out.p3(random.nextInt(1 << 24));
        out.p3(random.nextInt(1 << 24));
        out.p1(random.nextInt(6));
    }
}

Array<int8_t> texture(const Case& test, Random& random) {
    Writer out;
    const auto begin = [&](int type, int opcodes) {
        out.p1(0);
        out.p1(type);
        out.p1(type == 29 || random.nextInt(2) == 0 ? 255 : 16);  // rows kept; shapes need all of them
        out.p1(opcodes);
    };
    const bool coloured = random.nextInt(4) != 0;
    out.p1(3);
    begin(34, 2);  // noise,
    out.p1(4), out.p1(random.nextInt(256));
    out.p1(3), out.p1(1 + random.nextInt(6));
    begin(10, 1);  // coloured
    out.p1(0), out.p1(1 + random.nextInt(6));
    out.p1(0);
    if (test.parameters.size() == 1 && test.parameters[0] >= SHAPES) {
        begin(test.type, 2);
        out.p1(0), shapes(out, random, test.parameters[0] - SHAPES);
        out.p1(1), out.p1(random.nextInt(2));
    } else {
        begin(test.type, (int)test.parameters.size());
        for (size_t i = 0; i < test.parameters.size(); i++) {
            out.p1((int)i);
            if (test.parameters[i] == 1) out.p1(random.nextInt(2));
            else if (test.parameters[i] == 2) out.p2(1 + random.nextInt(4 * 4096));
            else out.p3(random.nextInt(1 << 24));
        }
    }
    for (int i = 0; i < test.inputs; i++) out.p1(coloured ? 1 : 0);
    out.p1(2);  // the operation gives both colour and transparency
    out.p1(2);
    Array<int8_t> bytes((int)out.bytes.size());
    for (int i = 0; i < bytes.length(); i++) bytes[i] = out.bytes[i];
    return bytes;
}

uint64_t hash;

template <typename T>
void add(const Array<T>& values) {
    for (int i = 0; i < values.length(); i++) hash = (hash ^ (uint32_t)values[i]) * 0x100000001b3ULL;
}

int run(const Case& test) {
    Random random(530 + test.type * 7 + (int)test.parameters[0]);
    hash = 0xcbf29ce484222325ULL;
    int threw = 0;
    for (int i = 0; i < 60; i++) {
        const int size = 32 << random.nextInt(3);
        Ref<Buffer> data = makeRef<Buffer>(texture(test, random));
        const bool transpose = random.nextInt(2) == 0, flip = random.nextInt(2) == 0;
        try {
            Ref<Texture> made = makeRef<Texture>(*data);
            add(made->drawArgb(size, transpose, flip, 0.7, nullptr, nullptr));
            add(made->drawRgba(size, transpose, 0.7, nullptr, nullptr));
        } catch (const jvm::Throwable&) {
            hash = (hash ^ 0xdead) * 0x100000001b3ULL;
            threw++;
        }
    }
    const bool ok = hash == test.expected && threw == 0;
    std::printf("%s %-16s 0x%016llxULL, %d threw\n", ok ? "ok  " : "FAIL", test.name, (unsigned long long)hash, threw);
    return ok ? 0 : 1;
}

// A sprite of its own, as there is no archive here to load one from
struct OwnSprite : TiledSpriteOp {
    Picture own;
    Picture load() override { return own; }
};

int tiledSprite(uint64_t expected) {
    Random random(18);
    hash = 0xcbf29ce484222325ULL;
    for (int i = 0; i < 40; i++) {
        OwnSprite op;
        const int size = 32 << random.nextInt(3);
        op.own.height = 1 + random.nextInt(40);
        op.own.width = op.own.height + random.nextInt(20);
        op.own.pixels = Array<int>(op.own.width * op.own.height);
        for (int p = 0; p < op.own.pixels.length(); p++) op.own.pixels[p] = random.nextInt(1 << 24);
        const TextureSize drawn(size, size);
        op.begin(drawn, nullptr, nullptr);
        for (int row = 0; row < size; row++) {
            const TextureOp::Colors colours = op.getColors(row);
            for (const int* channel : colours.channel) {
                for (int x = 0; x < size; x++) hash = (hash ^ (uint32_t)channel[x]) * 0x100000001b3ULL;
            }
        }
    }
    const bool ok = hash == expected;
    std::printf("%s %-16s 0x%016llxULL\n", ok ? "ok  " : "FAIL", "TiledSprite", (unsigned long long)hash);
    return ok ? 0 : 1;
}

} // namespace

int main() {
    clinitAll();
    const Case cases[] = {
        {"ColorMultiply", 11, 1, {2, 2, 2}, 0x2905d05d6ef98d03ULL},
        {"Kaleidoscope", 23, 1, {1}, 0x7030d91a397a7183ULL},
        {"ColorReplace", 25, 1, {2, 2, 2, 2, 3}, 0x79f7320d478facdbULL},
        {"Binary", 26, 1, {2, 2}, 0x48557c90a3eb4107ULL},
        {"ShapeBezier", 29, 0, {SHAPES + 1}, 0x584747c18f3f5a45ULL},
        {"ShapeEllipse", 29, 0, {SHAPES + 3}, 0xeb688442f0b88184ULL},
        {"ShapeCircle", 29, 0, {SHAPES + CIRCLE}, 0xc29f1f7f0c4b60e6ULL},
        {"ShapeLine", 29, 0, {SHAPES + 0}, 0xe92789d6c4eb3b1cULL},
        {"ShapeRect", 29, 0, {SHAPES + 2}, 0xeca56ad2ff366d44ULL},
        {"Mandelbrot", 31, 0, {2, 2, 2, 2}, 0xa63ebc6e6eee577bULL},
        {"NormalMap", 33, 1, {2, 1}, 0x4a3a6630603e4a17ULL},
        {"Emboss", 35, 1, {2}, 0x06f008451a184681ULL},
        {"WaveInterference", 37, 0, {2, 2, 2, 2, 2, 2, 2}, 0x26fec0fb5cf27671ULL},
    };
    int bad = 0;
    for (const Case& test : cases) bad += run(test);
    bad += tiledSprite(0x8ed836832c507435ULL);
    std::printf("test_textureops: %d failed\n", bad);
    return bad == 0 ? 0 : 1;
}
