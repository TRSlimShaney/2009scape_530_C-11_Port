#ifndef RT4_TEXTUREOP_H
#define RT4_TEXTUREOP_H

#include <cstdint>
#include <memory>
#include <vector>

#include "core/Object.h"

namespace rt4 {

class Buffer;
class Js5;
class Random;
class TextureProvider;

// The size a texture is drawn at, powers of 2, and where each column and row is from 0 to 4096.
struct TextureSize {
    TextureSize(int width, int height);

    const int width, height;
    const int widthMask, heightMask;
    std::vector<int> x, y;
};

// One operation of a texture. Textures are not pictures but recipes: operations that make a pattern,
// and others that change what their inputs make, down to one that gives the texture's colours. They
// are drawn row by row, each asking its inputs for the rows it needs. Values go from 0 to 4096, one
// for each pixel, or three (red, green and blue) from an operation that isn't monochrome.
class TextureOp {
public:
    struct Colors {
        const int* channel[3];
    };

    virtual ~TextureOp() = default;
    TextureOp(const TextureOp&) = delete;
    TextureOp& operator=(const TextureOp&) = delete;

    static std::unique_ptr<TextureOp> create(int type);

    virtual void decode(int parameter, Buffer& data) {}
    virtual void prepare() {}  // after the last parameter
    virtual int getSpriteId() const { return -1; }   // one that must be there first
    virtual int getTextureId() const { return -1; }  // another texture that must be there first

    // Before and after drawing
    void begin(const TextureSize& size, const Ref<Js5>& sprites, const Ref<TextureProvider>& textures);
    virtual void end();

    // They stay as they are until the operation has to give up the row for another.
    const int* getRow(int y);  // red, of colours
    Colors getColors(int y);

    std::vector<TextureOp*> inputs;
    int rowsKept = 255;  // 255 for all

protected:
    TextureOp(int inputCount, bool monochrome) : inputs(inputCount), monochrome(monochrome) {}

    // Draws a row. Which one is called depends on monochrome.
    virtual void draw(int y, int* out);
    virtual void draw(int y, int* const out[3]);

    // For operations that draw all rows at once: marks them as drawn, and gives any of them.
    void takeAllRows();
    int* rowOf(int y, int channel = 0);

    const TextureSize& size() const { return *size_; }

    bool monochrome;
    const Ref<Js5>* sprites = nullptr;  // while drawing
    const Ref<TextureProvider>* textures = nullptr;

private:
    // The place of a row among those kept. isNew: it still has to be drawn.
    int find(int y, bool& isNew);

    const TextureSize* size_ = nullptr;
    int capacity_ = 0;
    std::vector<int> pixels_;
    std::vector<int> placeOf_;  // of each row, or -1
    std::vector<int> recent_;   // the rows kept, last used first, unless all are
};

// Operations that do the same to each channel of their inputs.
class ChannelOp : public TextureOp {
protected:
    ChannelOp(int inputCount, bool monochrome) : TextureOp(inputCount, monochrome) {}

    virtual int sourceRow(int y) { return y; }  // the row it needs of its inputs
    virtual void drawChannel(const int* const in[], int* out) = 0;

    void draw(int y, int* out) override;
    void draw(int y, int* const out[3]) override;
};

// Tables that the operations share
int sine4096(int angle);    // of 256ths of a circle (the last is the first again), times 4096
int cosine4096(int angle);
int smoothstep4096(int x);  // from 0 to 4095
const std::vector<int8_t>& noisePermutation(int seed);  // 0 to 255 shuffled, twice

// A colour's red, green and blue, from 0 to 4080
inline int red4096(int rgb) { return (rgb >> 12) & 0xFF0; }
inline int green4096(int rgb) { return (rgb >> 4) & 0xFF0; }
inline int blue4096(int rgb) { return (rgb & 0xFF) << 4; }

// The operations by number, of each file; null for others'.
TextureOp* createPatternOp(int type);
TextureOp* createFilterOp(int type);
TextureOp* createPictureOp(int type);
TextureOp* createShapesOp();

} // namespace rt4

#endif
