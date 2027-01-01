// Not in the original: draws everything of SD's picture but the scene with the graphics chip of a PlayStation 2, at the size the
// television shows, which is smaller than the picture the interfaces are laid out for. The software renderer's shapes, sprites
// and fonts hand over to it while the picture they draw on is the one of the screen. It makes what the chip reads, and knows
// nothing of the console itself: on a computer ChipScreen stands for the chip.
#ifndef RT4_CHIPPAINTER_H
#define RT4_CHIPPAINTER_H

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "core/UniqueArray.h"
#include "graphics/PictureId.h"

namespace rt4 {

class ChipPainter {
public:
    // Takes what the chip reads: "count" times 128 bits. It may be overwritten when this returns.
    class Chip {
    public:
        virtual ~Chip() {}
        virtual void send(const uint64_t* words, int count) = 0;
        // All before it was sent. The scene belongs here; the part of the large picture, whose size begin() had.
        virtual void drawScene(int x, int y, int width, int height) = 0;
        virtual int picturePage() = 0;  // where the next picture is drawn
        virtual void finish() = 0;      // the picture is complete
    };
    // Where things are in the chip's memory, in pages of 2048 words
    struct Places {
        int atlas;  // ATLAS_WIDTH * ATLAS_HEIGHT words, or LARGE_HEIGHT; then the map's place and that of the depths are in it
        int map;    // MAP_SIZE * MAP_SIZE half words
    };
    enum { ATLAS_WIDTH = 512, ATLAS_HEIGHT = 448, LARGE_HEIGHT = 960, MAP_SIZE = 256 };

    ChipPainter(Chip& chip, int width, int height, const Places& places);  // the size that the television shows

    struct Clip {
        int left, top, right, bottom;
    };
    // The pixels of a picture. Each kind is as the software renderer has it.
    struct Source {
        enum Kind {
            COLORS,           // int: 0xRRGGBB, 0 is see-through
            OPACITIES,        // int: 0xAARRGGBB
            GLOW,             // the same, with a color also where the opacity is 0; never made smaller
            PLACES,           // uint8_t: among the colors, of which 0 is see-through
            PLACES_OPACITIES, // uint16_t: the same with an opacity in the upper byte
            INDEXED,          // uint8_t: among the colors, and place 0 is see-through
            MASK              // uint8_t: not 0 where it has the color it is drawn with
        };
        uint32_t id;  // PictureId's
        Kind kind;
        int width, height;
        const void* pixels;
        const int* colors;
        bool isWhole;  // nothing is see-through for its color
        bool isBrief;  // it won't come again. All such ones of about the same size share a place in the atlas
    };

    // Everything is in pixels of the large picture, of width by height.
    void begin(int width, int height, bool isLarge = false);  // isLarge: with the large atlas, for a picture with neither a scene nor a map
    void end();
    void flush();  // sends what there is so far

    void fill(const Clip& clip, int x, int y, int width, int height, int rgb, int alpha = 256);
    void drawLine(const Clip& clip, int x1, int y1, int x2, int y2, int rgb);
    void fillShape(const Clip& clip, const int (&x)[4], const int (&y)[4], int rgb);  // the corners in order around it
    // u to u2 of the source comes to x to x + width. tint: what its colors are multiplied with, or the color of a MASK
    void draw(const Clip& clip, const Source& source, float x, float y, float width, float height, float u, float v, float u2, float v2, int alpha = 256, int tint = 0xFFFFFF);
    // The same, in its own size, but only where the mask is, whose first row is the clip's. isMirrored: left is right
    void drawMasked(const Clip& clip, const Source& source, int x, int y, ArrayView<const int> starts, ArrayView<const int> widths, int tint = 0xFFFFFF);
    // The source's middleU, middleV comes to x, y; a pixel to the right is cosine, -sine in it, and one down sine, cosine.
    struct Turn {
        float x, y, middleU, middleV, sine, cosine;
    };
    void drawTurned(const Clip& clip, const Source& source, const Turn& turn);  // all of it
    // The mask's part at x, y. "source" is one of this kind, or null for a picture that was given to useMap.
    void drawTurnedMasked(const Source* source, const Turn& turn, int x, int y, ArrayView<const int> starts, ArrayView<const int> widths, int rows);
    // A part of a 565 picture, with black around it, that has everything near middleU, middleV
    void useMap(uint32_t id, const uint16_t* pixels, int width, int height, int border, float middleU, float middleV);
    void drawScene(int x, int y, int width, int height);

    struct Counts {  // of one picture
        int fills = 0, pictures = 0, turned = 0;
        int uploads = 0, uploaded = 0;  // bytes
        int words = 0;                  // of 128 bits, without what was uploaded
        int cleared = 0;                // how often the atlas was full
    };
    Counts counts;

private:
    enum { PART = 192, WORDS = 2048 };  // pixels of a source that go to the atlas together; 128-bit words sent at a time

    Chip& chip_;
    const int shownWidth_, shownHeight_;
    const Places places_;
    int width_ = 1, height_ = 1, atlasHeight_ = ATLAS_HEIGHT;
    float scaleX_ = 1, scaleY_ = 1;

    std::vector<uint64_t> words_;
    int used_ = 0, tag_ = -1;  // in 128 bits; where the registers that are being written began
    uint32_t color_ = 0;       // that the chip has now
    bool hasColor_ = false, usesMap_ = false, isScissored_ = false, isOwnSize_ = false;
    int sprites_ = -1;         // the kind that the chip draws now, or -1

    struct Spot {  // in the atlas
        uint16_t x, y, width, height;
    };
    std::unordered_map<uint64_t, Spot> spots_;
    std::unordered_map<uint64_t, uint64_t> briefOnes_;  // by the key of their place: which one is there
    enum { KNOWN = 256 };
    struct Known {
        uint32_t id = 0;
        Spot spot = {0, 0, 0, 0};
        Known() {}
        Known(uint32_t id, const Spot& spot) : id(id), spot(spot) {}
    } known_[KNOWN];  // some of them, to be found faster
    struct Narrow {  // a wide picture without most of its middle, which is the same all along
        bool isKnown = false;
        int left = 0, middle = 0, width = 0;  // columns: before the middle, or 0 if it isn't such a picture; in the middle; and of the picture without it
        PictureId id;
        std::vector<uint8_t> pixels;
    };
    std::unordered_map<uint32_t, Narrow> narrows_;  // by the picture's id
    enum { STEP = 4, COLUMNS = ATLAS_WIDTH / STEP };
    uint16_t filledTo_[COLUMNS] = {};  // how far down the atlas is used
    std::vector<uint32_t> made_, filled_;
    struct Map {
        uint32_t id = 0;
        int left = 0, top = 0, width = 0, height = 0;
    } map_;

    void set(int address, uint64_t value);
    void closeTag();
    void setUp();
    void useSprites(int kind);
    void useOther(int kind);
    void setColor(int rgb, int alpha);
    void setTexture(bool isMap);
    void setScissor(const Clip& clip);
    void noScissor();
    void corner(float x, float y);
    void corner(float x, float y, float u, float v);
    void drawOwnSize(const Source& source, float left, float top, float right, float bottom, float toU, float toV);
    const Narrow& narrowOf(const Source& source);
    void drawNarrow(const Clip& clip, const Source& source, const Narrow& narrow, float x, float y, float height, float u, float u2, float v, float v2, int alpha, int tint);
    bool takeRoom(int width, int height, Spot& spot);
    void clearAtlas();
    Spot place(const Source& source, int column, int row, bool isSmaller);
    void copy(const Source& source, int left, int top, int width, int height);
    void fillEmpty(const Source& source, int width, int height);
    void repeatEdges(int width, int height);
    void shrink(const Source& source, int left, int top, int width, int height, int toWidth, int toHeight);
    void upload(int page, int bufferWidth, bool isHalf, int x, int y, int width, int height, const void* pixels);
};

} // namespace rt4

#endif
