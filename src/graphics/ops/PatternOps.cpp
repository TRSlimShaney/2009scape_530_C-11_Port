// The texture operations without inputs that make a pattern.
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/Arithmetic.h"
#include "core/Errors.h"
#include "core/Buffer.h"
#include "core/Random.h"
#include "core/RandomUtils.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

namespace {

class PatternOp : public TextureOp {
protected:
    explicit PatternOp(bool monochrome = true) : TextureOp(0, monochrome) {}
};

// A position moved by some offset, back in the texture
int wrapped(int position) {
    while (position < 0) position += 4096;
    while (position > 4096) position -= 4096;
    return position;
}

// ---- plain -----------------------------------------------------------------------------------

class MonochromeFillOp : public PatternOp {
    int value = 4096;

    void decode(int parameter, Buffer& data) override {
        if (parameter == 0) value = (data.g1() << 12) / 255;
    }
    void draw(int, int* out) override { std::fill_n(out, size().width, value); }
};

class ColorFillOp : public PatternOp {
public:
    ColorFillOp() : PatternOp(false) {}

private:
    int color = 0;

    void decode(int parameter, Buffer& data) override {
        if (parameter == 0) color = data.g3();
    }
    void draw(int, int* const out[3]) override {
        std::fill_n(out[0], size().width, red4096(color));
        std::fill_n(out[1], size().width, green4096(color));
        std::fill_n(out[2], size().width, blue4096(color));
    }
};

class HorizontalGradientOp : public PatternOp {
    void draw(int, int* out) override { std::copy(size().x.begin(), size().x.end(), out); }
};

class VerticalGradientOp : public PatternOp {
    void draw(int y, int* out) override { std::fill_n(out, size().width, size().y[y]); }
};

// ---- bricks ----------------------------------------------------------------------------------

class BrickworkOp : public PatternOp {
    int columns = 4, rows = 8;
    int columnJitter = 409, rowJitter = 204;
    int columnOffset = 1024;  // of every other row
    int scrollY = 0;
    int mortarSize = 81;
    int brightnessVariation = 1024;

    std::vector<int> rowStarts_;                  // and the end of the last
    std::vector<std::vector<int>> columnStarts_;  // of each row, the same
    std::vector<std::vector<int>> brightness_;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: columns = data.g1(); break;
            case 1: rows = data.g1(); break;
            case 2: columnJitter = data.g2(); break;
            case 3: rowJitter = data.g2(); break;
            case 4: columnOffset = data.g2(); break;
            case 5: scrollY = data.g2(); break;
            case 6: mortarSize = data.g2(); break;
            case 7: brightnessVariation = data.g2(); break;
        }
    }

    void prepare() override {
        Random random(rows);
        const int rowHeight = divide(4096, rows), columnWidth = divide(4096, columns);
        const auto jittered = [&random](int length, int jitter) {
            const int amount = ((nextTextureInt(random, 4096) - 2048) * jitter) >> 12;
            return length + ((amount * (length / 2)) >> 12);
        };
        rowStarts_.assign(1, 0);
        columnStarts_.assign(rows, std::vector<int>(1, 0));
        brightness_.assign(rows, std::vector<int>());
        for (int row = 0; row < rows; row++) {
            if (row > 0) rowStarts_.push_back(rowStarts_.back() + jittered(rowHeight, rowJitter));
            std::vector<int>& starts = columnStarts_[row];
            for (int column = 0; column < columns; column++) {
                if (column > 0) starts.push_back(starts.back() + jittered(columnWidth, columnJitter));
                brightness_[row].push_back(brightnessVariation <= 0 ? 4096 : 4096 - nextTextureInt(random, brightnessVariation));
            }
            starts.push_back(4096);
        }
        rowStarts_.push_back(4096);
    }

    // The brick at a position, or -1 if that is mortar. index: the brick, also of the mortar
    int brickAt(const std::vector<int>& starts, int position, int& index) const {
        const int count = (int)starts.size() - 1;
        int next = 0;
        while (next < count && position >= starts[next]) next++;
        index = next - 1;
        const int half = mortarSize / 2;
        return starts[index] + half < position && position < starts[next] - half ? index : -1;
    }

    void draw(int y, int* out) override {
        int row, column;
        if (brickAt(rowStarts_, wrapped(size().y[y] + scrollY), row) < 0) {
            std::fill_n(out, size().width, 0);
            return;
        }
        const int offset = (4096 / columns * (row % 2 != 0 ? columnOffset : -columnOffset)) >> 12;
        for (int i = 0; i < size().width; i++) {
            const bool brick = brickAt(columnStarts_[row], wrapped(size().x[i] + offset), column) >= 0;
            out[i] = brick ? brightness_[row][column] : 0;
        }
    }
};

// Stones or bark: rows of rounded pieces of all sizes, each lying on the ones above it.
class BarkPatternOp : public PatternOp {
    int seed = 0;
    int minWidth = 1024, maxWidth = 2048;
    int minHeight = 409, maxHeight = 819;
    int roundness = 1024, roundnessVariation = 1024;
    int cornerMode = 0;
    int brightnessVariation = 1024;

    struct Piece {
        int left, right, bottom;
        bool covers(int x) const { return left <= x && x <= right; }
    };

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: seed = data.g1(); break;
            case 1: minWidth = data.g2(); break;
            case 2: maxWidth = data.g2(); break;
            case 3: minHeight = data.g2(); break;
            case 4: maxHeight = data.g2(); break;
            case 5: roundness = data.g2(); break;
            case 6: cornerMode = data.g1(); break;
            case 7: roundnessVariation = data.g2(); break;
            case 8: brightnessVariation = data.g2(); break;
        }
    }

    void draw(int, int*) override {
        takeAllRows();
        const int width = size().width, height = size().height;
        const int narrowest = (width * minWidth) >> 12, widest = (width * maxWidth) >> 12;
        const int lowest = (height * minHeight) >> 12, highest = (height * maxHeight) >> 12;
        if (highest <= 1) return;
        if (narrowest <= 0) throw DivisionError("pieces without a width");
        const auto inTexture = [width](int x) { return x < 0 ? x + width : x > width ? x - width : x; };

        Random random(seed);
        // Each row of pieces starts at another x; the pieces' own are from there.
        std::vector<Piece> above, current;
        int rowX = 0, aboveX = 0;
        size_t first = 0;  // the piece above that the next one starts at
        bool isLastRow = true;
        int left = 0;
        while (true) {
            int pieceWidth = narrowest + nextTextureInt(random, widest - narrowest);
            int pieceHeight = lowest + nextTextureInt(random, highest - lowest);
            const int right = std::min(left + pieceWidth, width);
            pieceWidth = right - left;
            int top = 0;
            if (!above.empty()) {
                const int shift = rowX - aboveX;
                const int end = inTexture(right + shift);
                const auto after = [&above, &first](int count) -> const Piece& { return above[(first + count) % above.size()]; };
                int more = 0;  // pieces above it than the first
                while (!after(more).covers(end)) more++;
                for (int i = 0; i <= more; i++) top = i == 0 ? after(0).bottom : std::max(top, after(i).bottom);
                if (more > 0) {
                    // Pieces above that don't reach down as far are made longer.
                    const int start = inTexture(left + shift);
                    for (int i = 0; i <= more; i++) {
                        const Piece& piece = after(i);
                        if (piece.bottom == top) continue;
                        const int from = end > start || piece.left != 0 ? std::max(start, piece.left) : 0;
                        const int to = end > start || piece.left == 0 ? std::min(end, piece.right) : width;
                        drawPiece(random, aboveX + from, piece.bottom, to - from, top - piece.bottom);
                    }
                }
                first = (first + more) % above.size();
            }
            if (top + pieceHeight <= height) isLastRow = false;
            else pieceHeight = height - top;
            drawPiece(random, rowX + left, top, pieceWidth, pieceHeight);
            current.push_back(Piece{left, right, top + pieceHeight});
            left = right;
            if (right == width) {
                if (isLastRow) return;
                isLastRow = true;
                above.swap(current);
                current.clear();
                left = 0;
                aboveX = rowX;
                rowX = nextTextureInt(random, width);
                first = 0;
                while (!above[first].covers(inTexture(rowX - aboveX))) first = (first + 1) % above.size();
            }
        }
    }

    // Fills part of a row, which can go on at its start
    void fill(int* row, int from, int count, int value) const {
        const int width = size().width;
        if (from + count <= width) {
            if (count > 0) std::fill_n(row + from, count, value);
        } else {
            if (from < width) std::fill(row + from, row + width, value);
            if (from + count > width) std::fill_n(row, from + count - width, value);
        }
    }

    void drawPiece(Random& random, int x, int top, int width, int height) {
        const int brightness = brightnessVariation > 0 ? 4096 - nextTextureInt(random, brightnessVariation) : 4096;
        const int cornerSize = (size().width / 8 * roundness) >> 12;
        const int variation = (roundnessVariation * cornerSize) >> 12;
        const int corner = cornerSize - (variation > 0 ? nextTextureInt(random, variation) : 0);
        if (x >= size().width) x -= size().width;
        if (corner <= 0) {
            for (int y = 0; y < height; y++) fill(rowOf(top + y), x, width, brightness);
            return;
        }
        if (height <= 0 || width <= 0) return;
        // Darker towards the edges
        const int cornerWidth = std::min(width / 2, corner), cornerHeight = std::min(height / 2, corner);
        for (int y = 0; y < height; y++) {
            int* const row = rowOf(top + y);
            const int fromEdge = y < cornerHeight ? y : height - y - 1;
            const bool nearEdge = fromEdge < cornerHeight;
            const int level = nearEdge ? fromEdge * brightness / cornerHeight : brightness;
            for (int i = 0; i < cornerWidth; i++) {
                int value = i * brightness / cornerWidth;
                if (nearEdge) value = cornerMode == 0 ? (value * level) >> 12 : std::min(value, level);
                row[(x + i) & size().widthMask] = row[(x + width - i - 1) & size().widthMask] = value;
            }
            fill(row, x + cornerWidth, width - cornerWidth * 2, level);
        }
    }
};

// ---- stripes, squares and waves --------------------------------------------------------------

class StripesOp : public PatternOp {
    int count = 10;
    int width = 2048;
    int direction = 0;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: count = data.g1(); break;
            case 1: width = data.g2(); break;
            case 2: direction = data.g1(); break;
        }
    }

    void draw(int row, int* out) override {
        const int step = divide(4096, count), span = (width * step) >> 12;
        const int y = size().y[row];
        for (int i = 0; i < size().width; i++) {
            const int x = size().x[i];
            const int position = direction == 0 ? y : direction == 1 ? x
                : direction == 2 ? ((x + y - 4096) >> 1) + 2048 : direction == 3 ? ((x - y) >> 1) + 2048 : 0;
            // The last stripe is as much longer as the stripes don't fill the texture.
            const int stripe = std::min(position / step, count - 1);
            out[i] = position >= 0 && position < 4096 && position < stripe * step + span ? 4096 : 0;
        }
    }
};

class SquareGridOp : public PatternOp {
    int repeatX = 1, repeatY = 1;
    int borderSize = 204;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: repeatX = data.g1(); break;
            case 1: repeatY = data.g1(); break;
            case 2: borderSize = data.g2(); break;
        }
    }

    void draw(int row, int* out) override {
        const int y = size().y[row];
        const int insideY = modulo(y, divide(4096, repeatY)) * repeatY;
        for (int i = 0; i < size().width; i++) {
            const int x = size().x[i];
            const int insideX = modulo(x, divide(4096, repeatX)) * repeatX;
            const int kind = (((repeatX * x) >> 12) - ((repeatY * y) >> 12)) & 3;
            const bool border = (insideY < borderSize && (kind != 1 || insideX < borderSize)) || (insideX < borderSize && kind != 0);
            out[i] = border ? 0 : 4096;
        }
    }
};

class DiamondOp : public PatternOp {
    int borderWidth = 585;

    void decode(int parameter, Buffer& data) override {
        if (parameter == 0) borderWidth = data.g2();
    }

    void draw(int row, int* out) override {
        const int y = size().y[row];
        const int inner = 2048 - borderWidth;
        const auto isMiddle = [&](int v) { return v > inner && v < borderWidth + 2048; };
        const auto isInside = [&](int v) { return v > borderWidth && v < 4096 - borderWidth; };
        const auto part = [&](int distance) { return divide(distance << 12, inner); };
        for (int i = 0; i < size().width; i++) {
            const int x = size().x[i];
            if (isInside(x) && isMiddle(y)) out[i] = 4096 - part(std::abs(2048 - x));
            else if (isMiddle(x)) out[i] = part(std::abs(y - 2048) - borderWidth);
            else if (y < borderWidth || y > 4096 - borderWidth) out[i] = part(std::abs(x - 2048) - borderWidth);
            else if (x >= borderWidth && x <= 4096 - borderWidth) out[i] = 0;
            else out[i] = 4096 - part(std::abs(2048 - y));
        }
    }
};

class WaveformOp : public PatternOp {
    int shape = 0;     // 0: diagonal stripes, otherwise rings
    int waveform = 0;  // 0: sine, 2: triangle, otherwise saw
    int frequency = 1;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: shape = data.g1(); break;
            case 1: waveform = data.g1(); break;
            case 3: frequency = data.g1(); break;
        }
    }

    void draw(int row, int* out) override {
        const int y = size().y[row];
        const int fromMiddleY = (y - 2048) >> 1;
        for (int i = 0; i < size().width; i++) {
            const int x = size().x[i];
            int value;
            if (shape == 0) {
                value = (x - y) * frequency;
            } else {
                const int fromMiddleX = (x - 2048) >> 1;
                const int squared = (fromMiddleX * fromMiddleX + fromMiddleY * fromMiddleY) >> 12;
                const int distance = truncToInt(std::sqrt((double)((float)squared / 4096.0f)) * 4096.0);
                value = truncToInt((double)(distance * frequency) * 3.141592653589793);
            }
            value &= 4095;
            if (waveform == 0) value = (sine4096(value >> 4) + 4096) >> 1;
            else if (waveform == 2) value = (2048 - std::abs(value - 2048)) << 1;
            out[i] = value;
        }
    }
};

// Two waves that cross, each as wide as another wave says
class WaveInterferenceOp : public PatternOp {
    int offsetX1 = 2048, offsetY1 = 0;
    int offsetX2 = 0, offsetY2 = 2048;
    int frequency = 12288, amplitude = 4096, divisor = 8192;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: offsetX1 = data.g2(); break;
            case 1: offsetY1 = data.g2(); break;
            case 2: offsetX2 = data.g2(); break;
            case 3: offsetY2 = data.g2(); break;
            case 4: frequency = data.g2(); break;
            case 5: amplitude = data.g2(); break;
            case 6: divisor = data.g2(); break;
        }
    }

    // Whether a point is in the wave: how far along it is, and how far from its middle
    bool isInside(int along, int across) const {
        const int phase = (along * frequency) >> 12;
        const int height = divide(cosine4096((phase * 255) >> 12) << 12, frequency);
        const int bound = (divide(height << 12, divisor) * amplitude) >> 12;
        return -bound < across && across < bound;
    }

    void draw(int row, int* out) override {
        const auto around = [](int position) {
            if (position < -2048) position += 4096;
            return position > 2048 ? position - 4096 : position;
        };
        const int y = size().y[row] - 2048;
        const int y1 = around(y + offsetY1), y2 = around(y + offsetY2);
        for (int i = 0; i < size().width; i++) {
            const int x = size().x[i] - 2048;
            const int x1 = around(x + offsetX1), x2 = around(x + offsetX2);
            out[i] = isInside(y1 - x1, y1 + x1) || isInside(x2 + y2, y2 - x2) ? 4096 : 0;
        }
    }
};

// ---- noise -----------------------------------------------------------------------------------

class NoiseOp : public PatternOp {
    void draw(int y, int* out) override {
        for (int i = 0; i < size().width; i++) {
            const int position = size().x[i] + size().y[y] * 57;
            const Wrapping n = position ^ (position << 1);
            out[i] = (4096 - ((n * (n * n * 15731 + 789221) + 1376312589) & INT_MAX) / 262144) % 4096;
        }
    }
};

// Cells around points that lie in a grid, more or less: how far each pixel is from the nearest ones.
class VoronoiOp : public PatternOp {
    int cellsX = 5, cellsY = 5;
    int seed = 0;
    int jitter = 2048;
    int output = 2;
    int metric = 1;

    std::vector<int16_t> offsets_;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: cellsX = cellsY = data.g1(); break;
            case 1: seed = data.g1(); break;
            case 2: jitter = data.g2(); break;
            case 3: output = data.g1(); break;
            case 4: metric = data.g1(); break;
            case 5: cellsX = data.g1(); break;
            case 6: cellsY = data.g1(); break;
        }
    }

    void prepare() override {
        Random random(seed);
        offsets_.assign(512, 0);
        if (jitter > 0) {
            for (int16_t& offset : offsets_) offset = (int16_t)nextTextureInt(random, jitter);
        }
    }

    int distance(int dx, int dy) const {
        switch (metric) {
            case 1: return (dy * dy + dx * dx) >> 12;
            case 2: return std::abs(dx) + std::abs(dy);
            case 3: return std::max(std::abs(dx), std::abs(dy));
            case 4: {
                const auto root = [](int d) { return truncToInt(std::sqrt((double)((float)std::abs(d) / 4096.0f)) * 4096.0); };
                const int sum = root(dx) + root(dy);
                return (sum * sum) >> 12;
            }
            case 5: return truncToInt(std::sqrt(std::sqrt((double)((float)(dy * dy + dx * dx) / 1.6777216E7f))) * 4096.0);
            default: return truncToInt(std::sqrt((double)((float)(dy * dy + dx * dx) / 1.6777216E7f)) * 4096.0);
        }
    }

    void draw(int row, int* out) override {
        const std::vector<int8_t>& permutation = noisePermutation(seed);
        const int y = cellsY * size().y[row] + 2048, cellY = y >> 12;
        for (int i = 0; i < size().width; i++) {
            const int x = cellsX * size().x[i] + 2048, cellX = x >> 12;
            int nearest[4] = {INT_MAX, INT_MAX, INT_MAX, INT_MAX};
            for (int cy = cellY - 1; cy <= cellY + 1; cy++) {
                const int hashY = permutation[(cy >= cellsY ? cy - cellsY : cy) & 0xFF] & 0xFF;
                for (int cx = cellX - 1; cx <= cellX + 1; cx++) {
                    const int point = (permutation[((cx >= cellsX ? cx - cellsX : cx) + hashY) & 0xFF] & 0xFF) * 2;
                    const int d = distance(x - (cx << 12) - offsets_[point], y - (cy << 12) - offsets_[point + 1]);
                    for (int place = 0; place < 4; place++) {
                        if (d >= nearest[place]) continue;
                        std::copy_backward(nearest + place, nearest + 3, nearest + 4);
                        nearest[place] = d;
                        break;
                    }
                }
            }
            switch (output) {
                case 0: out[i] = nearest[0]; break;
                case 1: out[i] = nearest[1]; break;
                case 2: out[i] = nearest[1] - nearest[0]; break;
                case 3: out[i] = nearest[2]; break;
                case 4: out[i] = nearest[3]; break;
            }
        }
    }
};

// Many short lines, each brighter towards one end
class LineScatterOp : public PatternOp {
    int seed = 0;
    int count = 2000;
    int length = 16;
    int angle = 0, angleSpread = 4096;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: seed = data.g1(); break;
            case 1: count = data.g2(); break;
            case 2: length = data.g1(); break;
            case 3: angle = data.g2(); break;
            case 4: angleSpread = data.g2(); break;
        }
    }

    void draw(int, int*) override {
        takeAllRows();
        Random random(seed);
        for (int i = 0; i < count; i++) {
            const int direction = angleSpread > 0 ? angle + nextTextureInt(random, angleSpread) - (angleSpread >> 1) : angle;
            int x0 = nextTextureInt(random, size().width);
            int y0 = nextTextureInt(random, size().height);
            int x1 = x0 + ((length * cosine4096(direction >> 4)) >> 12);
            int y1 = y0 + ((length * sine4096(direction >> 4)) >> 12);
            if (x0 == x1 && y0 == y1) continue;
            const bool steep = std::abs(y1 - y0) > std::abs(x1 - x0);
            if (steep) {
                std::swap(x0, y0);
                std::swap(x1, y1);
            }
            if (x0 > x1) {
                std::swap(x0, x1);
                std::swap(y0, y1);
            }
            const int distance = x1 - x0, rise = std::abs(y1 - y0);
            const int step = divide(2048, distance);
            const int darkest = 2048 - (nextTextureInt(random, 4096) >> 2);
            int error = -distance / 2;
            int y = y0;
            for (int x = x0; x < x1; x++) {
                // (The rows are the lines' x, unless steep: as in the original, this pattern lies on its side.)
                int* const row = rowOf(steep ? y & size().heightMask : x & size().widthMask);
                row[steep ? x & size().widthMask : y & size().heightMask] = step * (x - x0) + darkest;
                error += rise;
                if (error > 0) {
                    error -= distance;
                    y += y1 <= y0 ? -1 : 1;
                }
            }
        }
    }
};

class MandelbrotOp : public PatternOp {
    int zoom = 1365;
    int iterations = 20;
    int offsetX = 0, offsetY = 0;

    void decode(int parameter, Buffer& data) override {
        switch (parameter) {
            case 0: zoom = data.g2(); break;
            case 1: iterations = data.g2(); break;
            case 2: offsetX = data.g2(); break;
            case 3: offsetY = data.g2(); break;
        }
    }

    void draw(int row, int* out) override {
        const int cy = offsetY + divide(size().y[row] << 12, zoom);
        for (int i = 0; i < size().width; i++) {
            const int cx = offsetX + divide(size().x[i] << 12, zoom);
            Wrapping x = cx, y = cy;
            Wrapping xSquared = (x * x) >> 12, ySquared = (y * y) >> 12;
            int done = 0;
            while (xSquared + ySquared < 4 << 12 && done < iterations) {
                y = ((x * y) >> 12) * 2 + cy;
                x = xSquared - ySquared + cx;
                xSquared = (x * x) >> 12;
                ySquared = (y * y) >> 12;
                done++;
            }
            out[i] = done >= iterations - 1 ? 0 : divide(done << 12, iterations);
        }
    }
};

} // namespace

TextureOp* createPatternOp(int type) {
    switch (type) {
        case 0: return new MonochromeFillOp();
        case 1: return new ColorFillOp();
        case 2: return new HorizontalGradientOp();
        case 3: return new VerticalGradientOp();
        case 4: return new BrickworkOp();
        case 12: return new WaveformOp();
        case 13: return new NoiseOp();
        case 14: return new DiamondOp();
        case 15: return new VoronoiOp();
        case 16: return new SquareGridOp();
        case 27: return new StripesOp();
        case 28: return new BarkPatternOp();
        case 31: return new MandelbrotOp();
        case 37: return new WaveInterferenceOp();
        case 38: return new LineScatterOp();
        default: return nullptr;
    }
}

} // namespace rt4
