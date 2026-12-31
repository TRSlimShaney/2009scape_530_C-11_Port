// Not in the original: the triangles of an SD scene in the order they are drawn, farthest first, for something else to fill.
// On a PlayStation 2 that is its graphics chip, which leaves the processor all the pixels; here it is Rasteriser itself. The
// list has a fixed size: when it is full it is filled in, and begins again.
#ifndef RT4_TRIANGLELIST_H
#define RT4_TRIANGLELIST_H

#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "graphics/Rasteriser.h"

namespace rt4 {

class TriangleList {
public:
    static const int BYTES = 64 * 1024;
    static const int MOST_TEXTURES = 32;  // in one list

    enum Kind { FLAT, SHADED, GROUND_TEXTURE, MODEL_TEXTURE, MARK, MODELS };  // MODELS: those of Rasteriser up to a number come here

    struct Triangle {
        Kind kind;
        int alpha;                      // 0 is opaque
        Rasteriser::Point corners[3];   // MARK: the first one is a pixel (PlayerSight)
        int rgb;                        // of a FLAT one
        int texture;                    // its place in textures()
        Rasteriser::Place p, m, n;      // where the texture's corners are
        bool isGround;                  // Rasteriser::isGround
        int16_t bias;                   // 16 times Rasteriser::depthBias, if it has depths
    };
    struct Texture {
        int id;
        Texels pixels;  // kept, even if Textures lets go of it before the list is filled in
    };

    TriangleList() : words_(BYTES / 2) {}
    bool hasDepths = false;
    float bias = 0;  // of what is added
    bool isGround = false;  // the same

    // False if there is no room: the list has to be emptied first.
    bool add(const Triangle& triangle);
    bool addPlain(bool isFlat, int alpha, const Rasteriser::Point& a, const Rasteriser::Point& b, const Rasteriser::Point& c, int rgb);  // without a texture
    bool addModels(int end);
    bool addTextured(Triangle triangle, int id, const Texels& pixels);
    void clear();
    bool empty() const { return used_ == 0; }
    int bytes() const { return used_ * 2; }
    const std::vector<Texture>& textures() const { return textures_; }

    template <typename Do>
    void forEach(Do act) const {
        for (int at = 0; at < used_;) act(read(at));
    }

private:
    // Of each: its kind, IS_WIDE and alpha; x and y of the corners; their colours, or rgb; and with a texture its number and
    // the three places. IS_WIDE: the corners take 32 bits, not 16.
    enum { IS_WIDE = 8, IS_GROUND = 16, LONGEST = 1 + 2 * 9 + 1 + 2 * 9 + 8 };

    UniqueArray<uint16_t> words_;
    int used_ = 0;
    std::vector<Texture> textures_;

    Triangle read(int& at) const;
};

} // namespace rt4

#endif
