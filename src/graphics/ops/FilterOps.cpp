// The texture operations that change or combine what their inputs make.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/Arithmetic.h"
#include "core/Errors.h"
#include "core/Buffer.h"
#include "core/IntUtils.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

namespace {

// ---- each channel by itself ------------------------------------------------------------------

class ClampOp : public ChannelOp {
public:
    ClampOp() : ChannelOp(1, false) {}

private:
    int low = 0, high = 4096;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: low = data.g2(); break;
            case 1: high = data.g2(); break;
            case 2: monochrome = data.g1() == 1; break;
        }
    }
    void drawChannel(const int* const in[], int* out) override {
        for (int i = 0; i < size().width; i++) out[i] = ints::clamp(in[0][i], low, high);
    }
};

class RangeOp : public ChannelOp {
public:
    RangeOp() : ChannelOp(1, false) {}

private:
    int low = 1024, high = 3072;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: low = data.g2(); break;
            case 1: high = data.g2(); break;
            case 2: monochrome = data.g1() == 1; break;
        }
    }
    void drawChannel(const int* const in[], int* out) override {
        for (int i = 0; i < size().width; i++) out[i] = low + ((Wrapping(in[0][i]) * (high - low)) >> 12);
    }
};

class InvertOp : public ChannelOp {
public:
    InvertOp() : ChannelOp(1, false) {}

private:
    void decode(int parameter, Buffer& data) override {
        if (parameter == 0) monochrome = data.g1() == 1;
    }
    void drawChannel(const int* const in[], int* out) override {
        for (int i = 0; i < size().width; i++) out[i] = 4096 - in[0][i];
    }
};

class FlipOp : public ChannelOp {
public:
    FlipOp() : ChannelOp(1, false) {}

private:
    bool horizontal = true, vertical = true;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: horizontal = data.g1() == 1; break;
            case 1: vertical = data.g1() == 1; break;
            case 2: monochrome = data.g1() == 1; break;
        }
    }
    int sourceRow(int y) override { return vertical ? size().heightMask - y : y; }
    void drawChannel(const int* const in[], int* out) override {
        if (horizontal) std::reverse_copy(in[0], in[0] + size().width, out);
        else std::copy_n(in[0], size().width, out);
    }
};

class TileOp : public ChannelOp {
public:
    TileOp() : ChannelOp(1, false) {}

private:
    int tilesX = 4, tilesY = 4;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: tilesX = data.g1(); break;
            case 1: tilesY = data.g1(); break;
        }
    }
    static int inTile(int position, int length, int tiles) {
        const int tile = divide(length, tiles);
        return tile <= 0 ? 0 : position % tile * length / tile;
    }
    int sourceRow(int y) override { return inTile(y, size().height, tilesY); }
    void drawChannel(const int* const in[], int* out) override {
        for (int i = 0; i < size().width; i++) out[i] = in[0][inTile(i, size().width, tilesX)];
    }
};

class CombineOp : public ChannelOp {
public:
    CombineOp() : ChannelOp(2, false) {}

private:
    int function = 6;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: function = data.g1(); break;
            case 1: monochrome = data.g1() == 1; break;
        }
    }

    template <typename Function>
    void combine(const int* const in[], int* out, Function f) {
        for (int i = 0; i < size().width; i++) out[i] = f(in[0][i], in[1][i]);
    }

    void drawChannel(const int* const in[], int* out) override {
        switch (function) {
            case 1: combine(in, out, [](Wrapping a, Wrapping b) -> int { return a + b; }); break;
            case 2: combine(in, out, [](Wrapping a, Wrapping b) -> int { return a - b; }); break;
            case 3: combine(in, out, [](Wrapping a, Wrapping b) -> int { return (a * b) >> 12; }); break;
            case 4: combine(in, out, [](Wrapping a, Wrapping b) -> int { return b == 0 ? 4096 : divide(a << 12, b); }); break;
            case 5: combine(in, out, [](Wrapping a, Wrapping b) -> int { return 4096 - (((4096 - a) * (4096 - b)) >> 12); }); break;
            case 6: combine(in, out, [](Wrapping a, Wrapping b) -> int { return b < 2048 ? (a * b) >> 11 : 4096 - (((4096 - a) * (4096 - b)) >> 11); }); break;
            case 7: combine(in, out, [](Wrapping a, Wrapping b) -> int { return a == 4096 ? 4096 : divide(b << 12, 4096 - a); }); break;
            case 8: combine(in, out, [](Wrapping a, Wrapping b) -> int { return a == 0 ? 0 : 4096 - divide((4096 - b) << 12, a); }); break;
            case 9: combine(in, out, [](Wrapping a, Wrapping b) -> int { return std::min(a, b); }); break;
            case 10: combine(in, out, [](Wrapping a, Wrapping b) -> int { return std::max(a, b); }); break;
            case 11: combine(in, out, [](Wrapping a, Wrapping b) -> int { return std::abs(a - b); }); break;
            case 12: combine(in, out, [](Wrapping a, Wrapping b) -> int { return a + b - ((a * b) >> 11); }); break;
        }
    }
};

// The third input says how much of the first there is over the second.
class InterpolateOp : public ChannelOp {
public:
    InterpolateOp() : ChannelOp(3, false) {}

private:
    const int* mask = nullptr;

    void decode(int parameter, Buffer& data) override {
        if (parameter == 0) monochrome = data.g1() == 1;
    }
    int sourceRow(int y) override {
        mask = inputs[2]->getRow(y);
        return y;
    }
    void drawChannel(const int* const in[], int* out) override {
        for (int i = 0; i < size().width; i++) {
            const int part = mask[i];
            out[i] = part == 4096 ? in[0][i] : part == 0 ? in[1][i] : (int)((Wrapping(part) * in[0][i] + Wrapping(4096 - part) * in[1][i]) >> 12);
        }
    }
};

class BoxBlurOp : public TextureOp {
public:
    BoxBlurOp() : TextureOp(1, false) {}

private:
    int radiusX = 1, radiusY = 1;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: radiusX = data.g1(); break;
            case 1: radiusY = data.g1(); break;
            case 2: monochrome = data.g1() == 1; break;
        }
    }

    void blur(int y, int channels, int* const* out) {
        const int width = size().width, mask = size().widthMask;
        const int partX = 65536 / (radiusX * 2 + 1), partY = 65536 / (radiusY * 2 + 1);
        std::vector<int> sums((size_t)channels * width);
        for (int row = y - radiusY; row <= y + radiusY; row++) {
            Colors source;
            if (channels == 1) source.channel[0] = inputs[0]->getRow(row & size().heightMask);
            else source = inputs[0]->getColors(row & size().heightMask);
            for (int c = 0; c < channels; c++) {
                const int* const in = source.channel[c];
                int sum = 0;
                for (int x = -radiusX; x <= radiusX; x++) sum += in[x & mask];
                for (int x = 0; x < width; x++) {
                    sums[c * width + x] += (sum * partX) >> 16;
                    sum += in[(x + 1 + radiusX) & mask] - in[(x - radiusX) & mask];
                }
            }
        }
        for (int c = 0; c < channels; c++) {
            for (int x = 0; x < width; x++) out[c][x] = (sums[c * width + x] * partY) >> 16;
        }
    }
    void draw(int y, int* out) override { blur(y, 1, &out); }
    void draw(int y, int* const out[3]) override { blur(y, 3, out); }
};

// ---- each pixel from somewhere else ----------------------------------------------------------

// The first input, with its pixels moved around
class MoveOp : public TextureOp {
protected:
    explicit MoveOp(int inputCount) : TextureOp(inputCount, false) {}

    // Where the pixels of a row come from
    virtual void findSources(int y, std::vector<int>& xs, std::vector<int>& ys) = 0;

private:
    std::vector<int> xs, ys;

    void findSources(int y) {
        xs.resize(size().width);
        ys.resize(size().width);
        findSources(y, xs, ys);
    }
    void draw(int y, int* out) override {
        findSources(y);
        for (int i = 0; i < size().width; i++) out[i] = inputs[0]->getRow(ys[i])[xs[i]];
    }
    void draw(int y, int* const out[3]) override {
        findSources(y);
        for (int i = 0; i < size().width; i++) {
            const Colors colors = inputs[0]->getColors(ys[i]);
            for (int c = 0; c < 3; c++) out[c][i] = colors.channel[c][xs[i]];
        }
    }
};

// Each pixel comes from the direction the second input says, and from as far as the third.
class PolarDistortOp : public MoveOp {
public:
    PolarDistortOp() : MoveOp(3) {}

private:
    int amplitude = 32768;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: amplitude = data.g2() << 4; break;
            case 1: monochrome = data.g1() == 1; break;
        }
    }
    void findSources(int y, std::vector<int>& xs, std::vector<int>& ys) override {
        const int* const angles = inputs[1]->getRow(y);
        const int* const distances = inputs[2]->getRow(y);
        for (int i = 0; i < size().width; i++) {
            const int angle = monochrome ? angles[i] >> 4 : (int)((Wrapping(angles[i]) * 255) >> 12);
            const Wrapping distance = (Wrapping(distances[i]) * amplitude) >> 12;
            xs[i] = (i + (((distance * cosine4096(angle)) >> 12) >> 12)) & size().widthMask;
            ys[i] = (y + (((distance * sine4096(angle)) >> 12) >> 12)) & size().heightMask;
        }
    }
};

// One eighth of the input, mirrored into the others
class KaleidoscopeOp : public MoveOp {
public:
    KaleidoscopeOp() : MoveOp(1) {}

private:
    void decode(int parameter, Buffer& data) override {
        if (parameter == 0) monochrome = data.g1() == 1;
    }
    void findSources(int y, std::vector<int>& xs, std::vector<int>& ys) override {
        const double eighth = 0.7853981633974483;
        const int width = size().width, height = size().height;
        for (int i = 0; i < width; i++) {
            const double angle = (float)std::atan2((double)(size().x[i] - 2048), (double)(size().y[y] - 2048));
            int x, row;
            if (angle <= -3 * eighth) x = i, row = y;
            else if (angle <= -2 * eighth) x = y, row = i;
            else if (angle <= -eighth) x = width - y, row = i;
            else if (angle <= 0) x = i, row = height - y;
            else if (angle <= eighth) x = width - i, row = height - y;
            else if (angle <= 2 * eighth) x = width - y, row = height - i;
            else if (angle <= 3 * eighth) x = y, row = height - i;
            else if (angle <= 4 * eighth) x = width - i, row = y;
            else x = xs[i - 1], row = ys[i - 1];  // the middle column, pi being a little less than its float
            xs[i] = x & size().widthMask;
            ys[i] = row & size().heightMask;
        }
    }
};

// ---- monochrome ------------------------------------------------------------------------------

class MonochromeOp : public TextureOp {
public:
    MonochromeOp() : TextureOp(1, true) {}

private:
    void draw(int y, int* out) override {
        const Colors in = inputs[0]->getColors(y);
        for (int i = 0; i < size().width; i++) out[i] = (in.channel[0][i] + in.channel[1][i] + in.channel[2][i]) / 3;
    }
};

class BinaryOp : public ChannelOp {
public:
    BinaryOp() : ChannelOp(1, true) {}

private:
    int low = 0, high = 4096;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: low = data.g2(); break;
            case 1: high = data.g2(); break;
        }
    }
    void drawChannel(const int* const in[], int* out) override {
        for (int i = 0; i < size().width; i++) out[i] = low <= in[0][i] && in[0][i] <= high ? 4096 : 0;
    }
};

// Each value replaced by another, along a line through given points
class CurveOp : public ChannelOp {
public:
    CurveOp() : ChannelOp(1, true) {}

private:
    enum { LINEAR, COSINE, CUBIC };
    struct Point { int x, y; };

    int interpolation = LINEAR;
    std::vector<Point> points = {{0, 0}, {4096, 4096}};
    int curve[257];

    void decode(int parameter, Buffer& data) override {
        if (parameter != 0) return;
        interpolation = data.g1();
        points.resize(data.g1());
        for (Point& point : points) {
            point.x = data.g2();
            point.y = data.g2();
        }
    }

    void prepare() override {
        const int count = (int)points.size();
        if (count < 2) throw Error("Curve operation requires at least two markers");
        // The curve goes on past its ends.
        const int before = points[0].y * 2 - points[1].y;
        const int after = points[count - 2].y * 2 - points[count - 1].y;
        for (int i = 0; i < 257; i++) {
            const int x = i << 4;
            int next = 1;
            while (next < count - 1 && points[next].x <= x) next++;
            const Point from = points[next - 1], to = points[next];
            const int part = divide((x - from.x) << 12, to.x - from.x);
            int y;
            if (interpolation == CUBIC) {
                const int y0 = next >= 2 ? points[next - 2].y : before, y3 = next + 1 < count ? points[next + 1].y : after;
                const int a = y3 + from.y - to.y - y0;
                const int b = y0 - from.y - a;
                const int squared = (part * part) >> 12;
                y = from.y + ((squared * b) >> 12) + ((squared * ((part * a) >> 12)) >> 12) + (((to.y - y0) * part) >> 12);
            } else {
                const int weight = interpolation == COSINE ? (4096 - cosine4096(part >> 5)) >> 1 : part;
                y = (to.y * weight + from.y * (4096 - weight)) >> 12;
            }
            curve[i] = ints::clamp(y, -32767, 32767);
        }
    }

    void drawChannel(const int* const in[], int* out) override {
        for (int i = 0; i < size().width; i++) out[i] = curve[ints::clamp(in[0][i] >> 4, 0, 256)];
    }
};

// ---- the input as heights --------------------------------------------------------------------

// The input's slopes: how much higher it is on one side of each pixel than on the other.
class SlopeOp : public TextureOp {
protected:
    explicit SlopeOp(bool monochrome) : TextureOp(1, monochrome) {}

    struct Slopes {
        const int *above, *row, *below;
        int mask;
        int x(int i) const { return row[(i + 1) & mask] - row[(i - 1) & mask]; }
        int y(int i) const { return below[i] - above[i]; }
    };
    Slopes getSlopes(int y) {
        Slopes slopes;
        slopes.above = inputs[0]->getRow((y - 1) & size().heightMask);
        slopes.row = inputs[0]->getRow(y);
        slopes.below = inputs[0]->getRow((y + 1) & size().heightMask);
        slopes.mask = size().widthMask;
        return slopes;
    }
    // Of the vector across the surface that is 4096 high
    static int getLength(int dx, int dy) {
        const int x = dx >> 12, y = dy >> 12;
        const int squared = ((Wrapping(x) * x) >> 12) + ((Wrapping(y) * y) >> 12) + 4096;
        return truncToInt(std::sqrt((double)((float)squared / 4096.0f)) * 4096.0);
    }
};

class EmbossOp : public SlopeOp {
public:
    EmbossOp() : SlopeOp(true) {}

private:
    int strength = 4096;

    void decode(int parameter, Buffer& data) override {
        if (parameter == 0) strength = data.g2();
    }
    void draw(int y, int* out) override {
        const Slopes slopes = getSlopes(y);
        for (int i = 0; i < size().width; i++) {
            const int length = getLength(Wrapping(strength) * slopes.x(i), Wrapping(strength) * slopes.y(i));
            out[i] = 4096 - (length == 0 ? 0 : (4096 << 12) / length);
        }
    }
};

class NormalMapOp : public SlopeOp {
public:
    NormalMapOp() : SlopeOp(false) {}

private:
    int strength = 4096;
    bool aroundMiddle = true;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: strength = data.g2(); break;
            case 1: aroundMiddle = data.g1() == 1; break;
        }
    }
    void draw(int y, int* const out[3]) override {
        const Slopes slopes = getSlopes(y);
        for (int i = 0; i < size().width; i++) {
            const int dx = Wrapping(strength) * slopes.x(i), dy = Wrapping(strength) * slopes.y(i);
            const int length = getLength(dx, dy);
            const int normal[3] = {dx, dy, 4096 << 12};
            for (int c = 0; c < 3; c++) {
                const int value = length == 0 ? 0 : divide(normal[c], length);
                out[c][i] = aroundMiddle ? (value >> 1) + 2048 : value;
            }
        }
    }
};

// The input lit from one side
class BumpMapOp : public SlopeOp {
public:
    BumpMapOp() : SlopeOp(true) {}

private:
    int strength = 4096;
    int azimuth = 3216, elevation = 3216;
    int light[3];

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: strength = data.g2(); break;
            case 1: azimuth = data.g2(); break;
            case 2: elevation = data.g2(); break;
        }
    }

    void prepare() override {
        const double around = (double)((float)azimuth / 4096.0f), up = (double)((float)elevation / 4096.0f);
        light[0] = truncToInt(std::cos(up) * 4096.0 * std::sin(around));
        light[1] = truncToInt(std::cos(around) * std::cos(up) * 4096.0);
        light[2] = truncToInt(std::sin(up) * 4096.0);
        int squared = 0;
        for (int v : light) squared += (v * v) >> 12;
        const int length = truncToInt(std::sqrt((double)(squared >> 12)) * 4096.0);
        if (length == 0) return;
        for (int& v : light) v = (v << 12) / length;
    }

    // 255 divided by the length of (x, y, 1), with x and y from 0 to 255 for 0 to 1
    static int getUpwards(int x, int y) {
        static const std::vector<uint8_t> table = [] {
            std::vector<uint8_t> made;
            for (int i = 0; i < 256; i++) {
                for (int j = 0; j <= i; j++) {
                    made.push_back((uint8_t)truncToInt(255.0 / std::sqrt((double)((float)(j * j + i * i + 65535) / 65535.0f))));
                }
            }
            return made;
        }();
        return table[((y * (y + 1)) >> 1) + x];  // (made for x up to y; the original reads on for others)
    }

    void draw(int y, int* out) override {
        const int scale = ((size().width == 64 ? 2048 : 4096) * strength) >> 12;
        const Slopes slopes = getSlopes(y);
        for (int i = 0; i < size().width; i++) {
            const int dx = (-slopes.x(i) * scale) >> 12, dy = (slopes.y(i) * scale) >> 12;
            const int up = getUpwards(std::min(std::abs(dx >> 4), 255), std::min(std::abs(dy >> 4), 255));
            const int normal[3] = {(dx * up) >> 8, (dy * up) >> 8, (up * 4096) >> 8};
            out[i] = 0;
            for (int c = 0; c < 3; c++) out[i] += (normal[c] * light[c]) >> 12;
        }
    }
};

// ---- colours ---------------------------------------------------------------------------------

// The input's values as colours along a gradient
class ColorGradientOp : public TextureOp {
public:
    ColorGradientOp() : TextureOp(1, false) {}

private:
    struct Stop { int position, red, green, blue; };

    std::vector<Stop> stops = getPreset(1);
    int colors[257];

    static const std::vector<Stop>& getPreset(int number);

    void decode(int parameter, Buffer& data) override {
        if (parameter != 0) return;
        const int preset = data.g1();
        if (preset != 0) {
            stops = getPreset(preset);
            return;
        }
        stops.resize(data.g1());
        for (Stop& stop : stops) {
            stop.position = data.g2();
            stop.red = data.g1() << 4;
            stop.green = data.g1() << 4;
            stop.blue = data.g1() << 4;
        }
    }

    void prepare() override {
        std::fill_n(colors, 257, 0);
        if (stops.empty()) return;
        for (int i = 0; i < 257; i++) {
            const int position = i << 4;
            size_t next = 0;
            while (next < stops.size() && position >= stops[next].position) next++;
            const Stop from = stops[next == 0 ? 0 : next - 1], to = stops[std::min(next, stops.size() - 1)];
            const int part = next == 0 || next == stops.size() ? 0 : ((position - from.position) << 12) / (to.position - from.position);
            const auto mixed = [part](int a, int b) { return ints::clamp(((a * (4096 - part) + b * part) >> 12) >> 4, 0, 255); };
            colors[i] = mixed(from.red, to.red) << 16 | mixed(from.green, to.green) << 8 | mixed(from.blue, to.blue);
        }
    }

    void draw(int y, int* const out[3]) override {
        const int* const in = inputs[0]->getRow(y);
        for (int i = 0; i < size().width; i++) {
            const int color = colors[ints::clamp(in[i] >> 4, 0, 256)];
            out[0][i] = red4096(color);
            out[1][i] = green4096(color);
            out[2][i] = blue4096(color);
        }
    }
};

const std::vector<ColorGradientOp::Stop>& ColorGradientOp::getPreset(int number) {
    static const std::vector<std::vector<Stop>> presets = {
        {{0, 0, 0, 0}, {4096, 4096, 4096, 4096}},
        {{0, 2650, 2602, 2361}, {2867, 2313, 1799, 1558}, {3072, 2618, 1734, 1413}, {3276, 2296, 1220, 947},
         {3481, 2072, 963, 722}, {3686, 2730, 2152, 1766}, {3891, 2232, 1060, 915}, {4096, 1686, 1413, 1140}},
        {{0, 0, 0, 4096}, {663, 0, 4096, 4096}, {1363, 0, 4096, 0}, {2048, 4096, 4096, 0},
         {2727, 4096, 0, 0}, {3411, 4096, 0, 4096}, {4096, 0, 0, 4096}},
        {{0, 0, 0, 0}, {1843, 0, 0, 1493}, {2457, 0, 0, 2939}, {2781, 0, 1124, 3565},
         {3481, 546, 3084, 4031}, {4096, 4096, 4096, 4096}},
        {{0, 80, 192, 321}, {155, 321, 449, 562}, {389, 578, 690, 803}, {671, 947, 995, 1140},
         {897, 1285, 1397, 1509}, {1175, 1525, 1429, 1413}, {1368, 1734, 1461, 1333}, {1507, 1413, 1525, 1702},
         {1736, 1108, 1590, 2056}, {2088, 1766, 2056, 2666}, {2355, 2409, 2586, 3276}, {2691, 3116, 3148, 3228},
         {3031, 3806, 3710, 3196}, {3522, 3437, 3421, 3019}, {3727, 3116, 3148, 3228}, {4096, 2377, 2505, 2746}},
        {{2048, 0, 4096, 0}, {2867, 4096, 4096, 0}, {3276, 4096, 4096, 0}, {4096, 4096, 0, 0}},
    };
    if (number < 1 || number > (int)presets.size()) throw Error("Invalid gradient preset");
    return presets[number - 1];
}

// Greys times a colour; what isn't grey becomes the colour.
class ColorMultiplyOp : public TextureOp {
public:
    ColorMultiplyOp() : TextureOp(1, false) {}

private:
    int color[3] = {4096, 4096, 4096};

    void decode(int parameter, Buffer& data) override {
        if (parameter < 3) color[parameter] = data.g2();
    }
    void draw(int y, int* const out[3]) override {
        const Colors in = inputs[0]->getColors(y);
        for (int i = 0; i < size().width; i++) {
            const int grey = in.channel[0][i];
            const bool isGrey = grey == in.channel[1][i] && grey == in.channel[2][i];
            for (int c = 0; c < 3; c++) out[c][i] = isGrey ? (color[c] * grey) >> 12 : color[c];
        }
    }
};

// Changes the pixels that are about as given.
class ColorReplaceOp : public TextureOp {
public:
    ColorReplaceOp() : TextureOp(1, false) {}

private:
    int tolerance = 409;
    int target[3] = {0, 0, 0};
    int multiplier[3] = {4096, 4096, 4096};

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: tolerance = data.g2(); break;
            case 1: multiplier[2] = data.g2(); break;
            case 2: multiplier[1] = data.g2(); break;
            case 3: multiplier[0] = data.g2(); break;
            case 4: {
                // Only the green is right, in the original as well.
                const int color = data.g3();
                target[0] = (color & 0xFF0000) << 4;
                target[1] = green4096(color);
                target[2] = 0;
                break;
            }
        }
    }
    void draw(int y, int* const out[3]) override {
        const Colors in = inputs[0]->getColors(y);
        for (int i = 0; i < size().width; i++) {
            bool matches = true;
            for (int c = 0; c < 3; c++) matches = matches && std::abs(in.channel[c][i] - target[c]) <= tolerance;
            for (int c = 0; c < 3; c++) out[c][i] = matches ? (int)((Wrapping(multiplier[c]) * in.channel[c][i]) >> 12) : in.channel[c][i];
        }
    }
};

class HslAdjustOp : public TextureOp {
public:
    HslAdjustOp() : TextureOp(1, false) {}

private:
    int hueShift = 0, saturationShift = 0, lightnessShift = 0;
    int hue = 0, saturation = 0, lightness = 0;
    int rgb[3] = {0, 0, 0};

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: hueShift = data.g2b(); break;
            case 1: saturationShift = (data.g1b() << 12) / 100; break;
            case 2: lightnessShift = (data.g1b() << 12) / 100; break;
        }
    }

    void toHsl(int r, int g, int b) {
        const int high = std::max(r, std::max(g, b)), low = std::min(r, std::min(g, b));
        const int delta = high - low;
        hue = 0;
        if (delta > 0) {
            const int fromR = divide((high - r) << 12, delta), fromG = divide((high - g) << 12, delta), fromB = divide((high - b) << 12, delta);
            if (r == high) hue = low == g ? fromB + 20480 : 4096 - fromG;
            else if (g == high) hue = low == b ? fromR + 4096 : 12288 - fromB;
            else hue = low == r ? fromG + 12288 : 20480 - fromR;
            hue /= 6;
        }
        lightness = (low + high) / 2;
        saturation = lightness > 0 && lightness < 4096 ? divide(delta << 12, lightness > 2048 ? 8192 - lightness * 2 : lightness * 2) : 0;
    }

    void toRgb() {
        const int high = lightness <= 2048 ? (lightness * (saturation + 4096)) >> 12 : lightness + saturation - ((lightness * saturation) >> 12);
        if (high <= 0) {
            rgb[0] = rgb[1] = rgb[2] = lightness;
            return;
        }
        const int low = lightness * 2 - high;
        const int sector = (hue * 6) >> 12;
        const int part = hue * 6 - (sector << 12);
        const int step = (((high * divide((high - low) << 12, high)) >> 12) * part) >> 12;
        const int rising = low + step, falling = high - step;
        const auto set = [this](int r, int g, int b) { rgb[0] = r, rgb[1] = g, rgb[2] = b; };
        switch (sector) {
            case 0: set(high, rising, low); break;
            case 1: set(falling, high, low); break;
            case 2: set(low, high, rising); break;
            case 3: set(low, falling, high); break;
            case 4: set(rising, low, high); break;
            case 5: set(high, low, falling); break;
            // A hue of exactly 4096 stays what the pixel before was, as in the original.
        }
    }

    void draw(int y, int* const out[3]) override {
        const Colors in = inputs[0]->getColors(y);
        for (int i = 0; i < size().width; i++) {
            toHsl(in.channel[0][i], in.channel[1][i], in.channel[2][i]);
            lightness = ints::clamp(lightness + lightnessShift, 0, 4096);
            saturation = ints::clamp(saturation + saturationShift, 0, 4096);
            hue += hueShift;
            while (hue < 0) hue += 4096;
            while (hue > 4096) hue -= 4096;
            toRgb();
            for (int c = 0; c < 3; c++) out[c][i] = rgb[c];
        }
    }
};

} // namespace

TextureOp* createFilterOp(int type) {
    switch (type) {
        case 5: return new BoxBlurOp();
        case 6: return new ClampOp();
        case 7: return new CombineOp();
        case 8: return new CurveOp();
        case 9: return new FlipOp();
        case 10: return new ColorGradientOp();
        case 11: return new ColorMultiplyOp();
        case 17: return new HslAdjustOp();
        case 19: return new PolarDistortOp();
        case 20: return new TileOp();
        case 21: return new InterpolateOp();
        case 22: return new InvertOp();
        case 23: return new KaleidoscopeOp();
        case 24: return new MonochromeOp();
        case 25: return new ColorReplaceOp();
        case 26: return new BinaryOp();
        case 30: return new RangeOp();
        case 32: return new BumpMapOp();
        case 33: return new NormalMapOp();
        case 35: return new EmbossOp();
        default: return nullptr;
    }
}

} // namespace rt4
