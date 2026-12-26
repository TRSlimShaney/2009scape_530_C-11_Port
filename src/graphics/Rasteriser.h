#ifndef RT4_RASTERISER_H
#define RT4_RASTERISER_H

#include <cstdint>

#include "core/Array.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Textures;

// Fills triangles on the picture of SoftwareRaster, inside the clip it had at the last "prepare".
// Their coordinates are from the corner of that clip.
class Rasteriser {
public:
    static Owned<Textures> textures;
    // 0xRRGGBB of the game's own colors: hue (6 bits), saturation (3), lightness (7)
    static UniqueArray<int> palette;
    static void setBrightness(float brightness);  // 1 is dark, less is brighter

    static int width, height;
    static int centerX, centerY;  // what the camera looks at
    static int screenLowerX, screenUpperX, screenLowerY, screenUpperY;  // the edges, from there
    static int screenMargin;  // what is this far outside may still be seen, as OpenGL's view is more exact than the numbers here
    static void prepare();
    static void setCenter(int x, int y);  // on the whole picture
    static void resetCenter();            // to the middle of the clip
    static int left();  // of the clip
    static int top();

    static int alpha;           // of the next triangles; 0 is opaque
    static bool smoothShading;  // every pixel has a color of its own, not every fourth
    // Set when a texture is replaced by its average color; it may not be ready yet.
    static bool replacedTexture;

    struct Point {
        int x, y;
        int color;
    };
    struct Place {  // seen from the camera
        int x, y, z;
    };

    static void fillTriangle(const Point& a, const Point& b, const Point& c, int rgb);  // the points' colors don't count
    static void fillGouraudTriangle(const Point& a, const Point& b, const Point& c);    // these are places in the palette
    // The points' colors are how light it is there. The texture's corners are at p, m (to the right) and
    // n (down). On the ground it is only right at both ends of a line of pixels; on models at every
    // eighth pixel too.
    static void fillGroundTexture(const Point& a, const Point& b, const Point& c, const Place& p, const Place& m, const Place& n, int texture);
    static void fillModelTexture(const Point& a, const Point& b, const Point& c, const Place& p, const Place& m, const Place& n, int texture);
    // In a picture of this width: sets them to 1. The triangle should fit; throws if it goes past the first or last pixel.
    static void fillMask(const Array<int8_t>& pixels, int width, const Point& a, const Point& b, const Point& c);

private:
    static float brightness_;
    static int origin_;  // the place of the clip's corner in the pixels

    static void setEdges();
    static void makePalette();
};

} // namespace rt4

#endif
