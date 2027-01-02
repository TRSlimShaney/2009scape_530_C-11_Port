#ifndef RT4_RASTERISER_H
#define RT4_RASTERISER_H

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include <cstdint>

#include "core/Array.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"
#include "core/Object.h"
#include "graphics/ModelView.h"
#include "graphics/Texels.h"

namespace rt4 {

class Client;
class ChipFiller;
class Textures;
class SceneSaver;
class SceneTaker;
class SoftwareModel;
class TriangleList;

// Fills triangles on the picture of SoftwareRaster, inside the clip it had at the last "prepare".
// Their coordinates are from the corner of that clip.
class Rasteriser {
    Client& client_;


public:
    explicit Rasteriser(Client& client);
    ~Rasteriser();

    Owned<Textures> textures;
    // 0xRRGGBB of the game's own colors: hue (6 bits), saturation (3), lightness (7)
    UniqueArray<int> palette = UniqueArray<int>(65536);
    void setBrightness(float brightness);  // 1 is dark, less is brighter

    int width = 0, height = 0;
    int centerX = 0, centerY = 0;  // what the camera looks at
    int screenLowerX = 0, screenUpperX = 0, screenLowerY = 0, screenUpperY = 0;  // the edges, from there
    int screenMargin = 0;  // what is this far outside may still be seen, as OpenGL's view is more exact than the numbers here
    // Not in the original: how much larger SD's scene is drawn than at 512 pixels for each unit at a distance of one, times 256.
    // And across, where the television's pixels aren't as wide as they are high.
    int zoom = 256, zoomAcross = 256;
    int zoomed(int down) const { return zoom == 256 ? down : (int)((int64_t)down * zoom >> 8); }
    int zoomedAcross(int across) const { return zoomAcross == 256 ? across : (int)((int64_t)across * zoomAcross >> 8); }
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
        int depth;  // not in the original: how far away it is in 16ths, if usesDepth

        Point() : x(0), y(0), color(0), depth(0) {}
        Point(int x, int y, int color, int depth = 0) : x(x), y(y), color(color), depth(depth) {}
    };
    struct Place {  // seen from the camera
        int x, y, z;
    };

    void fillTriangle(const Point& a, const Point& b, const Point& c, int rgb, bool isInside = false);  // the points' colors don't count
    void fillGouraudTriangle(const Point& a, const Point& b, const Point& c, bool isInside = false);    // these are places in the palette
    // isInside: it can't be isNowhere.
    // The points' colors are how light it is there. The texture's corners are at p, m (to the right) and
    // n (down). On the ground it is only right at both ends of a line of pixels; on models at every
    // eighth pixel too.
    void fillGroundTexture(const Point& a, const Point& b, const Point& c, const Place& p, const Place& m, const Place& n, int texture);
    void fillModelTexture(const Point& a, const Point& b, const Point& c, const Place& p, const Place& m, const Place& n, int texture);
    // In a picture of this width: sets them to 1. The triangle should fit; throws if it goes past the first or last pixel.
    static void fillMask(const Array<int8_t>& pixels, int width, const Point& a, const Point& b, const Point& c);

    // Not in the original: while there is one of these, and usesList is on, the triangles on the picture there was at the
    // start go by way of a TriangleList. They are on the picture when it is gone.
    bool usesList;  // in SD's console profile it is
    bool fillsAsChip = false;  // the list, with ChipFiller
    SceneTaker* taker = nullptr;  // takes the scene at once, without a list. Needs usesDepth and fillsAsChip.
    bool leavesOut = false;    // for ps2/client: what the list has is thrown away, as a console's own chips would draw it
    // And a trial: the list has the depth of each triangle, and most models as a whole. A PlayStation 2's vector unit would
    // turn those and hand their triangles to the chip in any order; here SoftwareModel::drawAsUnit does. Needs the other two.
    bool usesDepth = false;
    float depthBias = 0;  // of what is drawn next: how much nearer it counts, at 3000 (as GlRenderer::setDepthBias)
    bool isGround = false;  // what is drawn next leaves no depth: whatever comes later and stands on it is before it
    bool isTaken() const { return taker != nullptr && isListing(); }
    bool takesModels() const { return usesDepth && fillsAsChip && isListing(); }
    void addModel(const Ref<SoftwareModel>& model, const ModelView& view, bool hasSeeThrough, bool moves);  // moves: it was made for this frame
    // Writes the next scene that is drawn to a file. False if it isn't drawn with whole models.
    bool saveScene(const std::string& path);
    SceneSaver* saver() const { return saver_.get(); }  // null unless a scene is being saved
    Texels texelsOf(int texture);  // that are drawn, or null if they aren't ready
    class Listing {
    public:
        explicit Listing(Rasteriser& rasteriser);
        ~Listing();
        Listing(const Listing&) = delete;
        Listing& operator=(const Listing&) = delete;

    private:
        Rasteriser& rasteriser_;
        const bool isOn_;
    };
    // Not in the original: none of its pixels are on the picture, or it has none, for certain.
    bool isNowhere(const Point& a, const Point& b, const Point& c) const {
        // Farther away the numbers of its sides wrap around, and may end up on the picture.
        const auto isNear = [](const Point& one) { return one.x >= -16384 && one.x < 16384 && one.y >= -16384 && one.y < 16384; };
        if (!isNear(a) || !isNear(b) || !isNear(c)) return false;
        const int left = std::min(std::min(a.x, b.x), c.x), right = std::max(std::max(a.x, b.x), c.x);
        const int top = std::min(std::min(a.y, b.y), c.y), bottom = std::max(std::max(a.y, b.y), c.y);
        return right <= 0 || left >= width || bottom <= 0 || top >= height || left == right || top == bottom;
    }

    void mark(int x, int y);  // sets MARK in a pixel, when what was drawn before is there
    static const int MARK = 1 << 24;  // above the colour; whatever is drawn there takes it away

    struct Counts {  // of one picture
        int flat = 0, shaded = 0, textured = 0;
        int seeThrough = 0;  // of all these
        int chipPixels = 0, chipCut = 0;  // of ChipFiller
        int leftOut = 0;     // because they are nowhere on the picture
        int lists = 0, bytes = 0;
        int textures = 0;    // that the lists have, together
        int models = 0, modelTriangles = 0;  // that were handed over as a whole
        int copied = 0;      // bytes of those that move
        int withSeeThrough = 0;
        int triangles() const { return flat + shaded + textured; }
    };
    Counts counts;  // of the last one with a list

private:
    float brightness_ = 1.0f;
    std::unique_ptr<TriangleList> list_, late_;  // late_: with depths, what is see-through, which comes when all else up to the next ground is there
    std::unique_ptr<ChipFiller> chip_;
    struct WholeModel {
        Ref<SoftwareModel> model;
        ModelView view;
        float bias;
        bool moves;
        bool hasSeeThrough;  // drawn when all else up to the next ground is there, in the order of the models
    };
    std::vector<WholeModel> models_;
    std::unique_ptr<SceneSaver> saver_;  // of the scene that is drawn, or null
    std::string saveTo_;                 // the next one, or empty
    bool isUnit_ = false;  // what is filled goes to the chip at once
    void toChip(int kind, const Point& a, const Point& b, const Point& c, int rgb, const Place* places, int texture, const Texels* texels);  // of a TriangleList
    void fillModels(size_t end);
    bool waitsSeeThrough_ = false;  // one of them has such parts
    size_t modelsFilled_ = 0, unitAt_ = 0;  // up to where they are in the list, and are filled
    const int* listPicture_ = nullptr;  // null if the triangles are drawn at once

    bool isListing() const;
    template <typename Add> void toList(Add add);
    void fillList();
    void fillListAsChip();
    void fillAsChip(const TriangleList& list);
    void drawTriangle(const Point& a, const Point& b, const Point& c, int rgb);
    void drawGouraudTriangle(const Point& a, const Point& b, const Point& c);
    void fillTexture(const Point& a, const Point& b, const Point& c, const Place& p, const Place& m, const Place& n, const Texels& texels, int texture, bool onModel);
    void drawTexture(const Point& a, const Point& b, const Point& c, const Place& p, const Place& m, const Place& n, const Texels& texels, int texture, bool onModel);
    int origin_ = 0;  // the place of the clip's corner in the pixels

    void setEdges();
    void makePalette();
};

} // namespace rt4

#endif
