#ifndef RT4_RASTERISER_H
#define RT4_RASTERISER_H

#include <vector>

#include <cstdint>

#include "core/Array.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Client;
class Textures;

// Fills triangles on the picture of SoftwareRaster, inside the clip it had at the last "prepare".
// Their coordinates are from the corner of that clip.
class Rasteriser {
    Client& client_;


public:
    explicit Rasteriser(Client& client);

    Owned<Textures> textures;
    // 0xRRGGBB of the game's own colors: hue (6 bits), saturation (3), lightness (7)
    UniqueArray<int> palette = UniqueArray<int>(65536);
    void setBrightness(float brightness);  // 1 is dark, less is brighter

    int width = 0, height = 0;
    int centerX = 0, centerY = 0;  // what the camera looks at
    int screenLowerX = 0, screenUpperX = 0, screenLowerY = 0, screenUpperY = 0;  // the edges, from there
    int screenMargin = 0;  // what is this far outside may still be seen, as OpenGL's view is more exact than the numbers here
    void prepare();
    void setCenter(int x, int y);  // on the whole picture
    void resetCenter();            // to the middle of the clip
    int left();  // of the clip
    int top();

    int alpha = 0;           // of the next triangles; 0 is opaque
    std::vector<char> sharedVertices, otherSharedVertices;  // while RawModel merges normals
    bool sortsByQuicksort = false;  // a model's triangles
    bool smoothShading = false;  // every pixel has a color of its own, not every fourth
    // Set when a texture is replaced by its average color; it may not be ready yet.
    bool replacedTexture = false;

    struct Point {
        int x, y;
        int color;
    };
    struct Place {  // seen from the camera
        int x, y, z;
    };

    void fillTriangle(const Point& a, const Point& b, const Point& c, int rgb);  // the points' colors don't count
    void fillGouraudTriangle(const Point& a, const Point& b, const Point& c);    // these are places in the palette
    // The points' colors are how light it is there. The texture's corners are at p, m (to the right) and
    // n (down). On the ground it is only right at both ends of a line of pixels; on models at every
    // eighth pixel too.
    void fillGroundTexture(const Point& a, const Point& b, const Point& c, const Place& p, const Place& m, const Place& n, int texture);
    void fillModelTexture(const Point& a, const Point& b, const Point& c, const Place& p, const Place& m, const Place& n, int texture);
    // In a picture of this width: sets them to 1. The triangle should fit; throws if it goes past the first or last pixel.
    static void fillMask(const Array<int8_t>& pixels, int width, const Point& a, const Point& b, const Point& c);

private:
    float brightness_ = 1.0f;
    int origin_ = 0;  // the place of the clip's corner in the pixels

    void setEdges();
    void makePalette();
};

} // namespace rt4

#endif
