// Turns a scene (SceneFile.h) into what a PlayStation 2 needs to draw it: a chain of pieces that its DMA controller sends to
// vector unit 1 (vu1.vsm), which hands the triangles to the graphics chip. It knows nothing of the console's own functions,
// so that it also runs on a PC, where Pretend.cpp stands for the hardware.
#ifndef RT4_PS2_FRAME_H
#define RT4_PS2_FRAME_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include "SceneFile.h"

namespace ps2 {

// Memory that the DMA controller reads from, given out from front to back
class Room {
public:
    Room(void* memory, uint32_t address, size_t bytes) : memory_(static_cast<uint8_t*>(memory)), address_(address), bytes_(bytes) {}
    const uint32_t* start() const { return reinterpret_cast<const uint32_t*>(memory_); }
    uint32_t* next() { return reinterpret_cast<uint32_t*>(memory_ + used_); }
    void take(const uint32_t* end);  // up to there
    uint32_t addressOf(const uint32_t* at) const { return address_ + (uint32_t)(reinterpret_cast<const uint8_t*>(at) - memory_); }
    const uint8_t* at(uint32_t address) const { return memory_ + (address - address_); }
    void clear() { used_ = 0; }
    size_t used() const { return used_; }
    bool hasRoom(size_t bytes) const { return used_ + bytes <= bytes_; }
    size_t left() const { return bytes_ - used_; }

private:
    uint8_t* const memory_;
    const uint32_t address_;
    const size_t bytes_;
    size_t used_ = 0;
};

struct Programs {  // where they begin, in pairs of instructions
    int shared, plain, textured, copied;
};

// What the graphics chip's memory has where
struct Target {
    static const int WIDTH = 512, HEIGHT = 448;
    int depthPage;                    // of 2048 words
    std::vector<uint64_t> textures;   // TEX0 of each of the scene's
};

struct Batch {  // some triangles of a shape, as the vector unit takes them after a matrix
    uint32_t address;
    int quadwords;
    uint32_t firstCorner;  // of Built::corners, for a model that moves
    int corners;           // or 0 if they are in it already
    uint32_t group, firstFace;  // of the shape
    int faces;
};

struct Shape {  // a scene::Shape, wherever its parts are
    const int16_t* vertices;  // "step" numbers for each: x, y and z, and a 0 if there are four
    uint32_t vertexCount;
    const scene::Face* faces;
    const scene::FaceUv* uvs;
    const scene::Group* groups;
    uint32_t groupCount;
    int16_t lowest[3], highest[3];
    int step;
};

// Of a shape. One that moves only gets its corners anew in every frame, not its colors, and what is seen through as
// a whole, which is little.
struct Built {
    std::vector<Batch> batches, seeThrough;
    std::vector<uint16_t> corners;  // which of the shape's each batch takes, one batch after the other
    bool isMade = false;
};

// Makes the pieces of a chain: for Frame, and for the client's own scene (client/Live.h)
class Pieces {
public:
    Pieces(const Programs& programs, const Target& target) : programs_(programs), target_(target) {}

    void look(int width, int height, int centerX, int centerY, const uint32_t* palette);  // at a picture of this size, made as large as the television's; the palette is 0xRRGGBB
    void lookAtPart(int left, int top, int width, int height, int centerX, int centerY, const uint32_t* palette);  // at a part of the television's picture, pixel by pixel; the center is counted from its corner
    void setTexture(size_t number, uint64_t tex0);

    struct Choice {
        int picturePage = 0;      // where it is drawn, in 2048 words
        bool onlyMoving = false;  // leaves out all but the models that move
        bool fills = true;        // or the chip gets every triangle, but only a single pixel of the picture may change
        bool waits = false;       // the unit's input waits before each batch until the chip has all of the one before
        bool cutsOff = true;      // or the models that the processor has to turn are left out
    };
    bool setUpUnit(Room& room) const;
    bool setUpChip(Room& room, const Choice& choice);  // and clears the picture
    bool buildShared(const Shape& shape, bool moves, Room& room, Built& to) const;
    bool buildSeeThrough(const Shape& shape, Room& room, std::vector<Batch>& to) const;
    // False if there wasn't enough room.
    enum Reach {
        WITHIN,    // what the chip knows
        TOO_FAR,   // or too close: some of it may have to be cut off
        BESIDE     // the picture, all of it
    };
    Reach reachOf(const Shape& shape, const scene::Placement& placement) const;  // by its box
    bool place(Room& room, const Shape& shape, const Built& built, const scene::Placement& placement, Reach reach, bool seeThrough);
    bool copy(Room& room, const scene::Corner* corners, int triangles, int texture, bool isSeeThrough, bool leavesDepth) const;
    bool copyRegisters(Room& room, const uint64_t (*registers)[2], int count) const;
    static bool jump(Room& room, uint32_t*& from);  // what comes next is passed over, until land() says where it goes on
    static void land(Room& room, uint32_t* from);
    static void finish(Room& room);  // the chain ends here

    struct Counts {
        int placements = 0, moving = 0;
        int near = 0;              // that reach out of what the chip knows
        int turned = 0;            // triangles of those that the processor had to turn and cut off
        int leftOut = 0;           // triangles of those that are beside the picture
        int triangles = 0;         // handed to the vector unit
        int movingTriangles = 0;   // of what moves
        int corners = 0;           // that were written for this frame
        int copied = 0;            // that were on the picture already
        int batches = 0;
    };
    Counts counts;

protected:
    const Programs programs_;
    Target target_;
    int width_ = 1, height_ = 1, centerX_ = 0, centerY_ = 0;
    const uint32_t* palette_ = nullptr;
    int left_ = 0, top_ = 0;  // where it is on the television's
    float scaleX_ = 1, scaleY_ = 1, middleX_ = 0, middleY_ = 0;  // from that picture to the chip's places
    bool waits_ = false, cutsOff_ = true;  // of Choice

    std::vector<Batch> anew_;
    std::vector<scene::Corner> cut_;
    struct Seen {
        float x, y, z;    // before the camera
        uint8_t tooFar;   // a bit for each side where it reaches out of what the chip knows, or is too close
        uint8_t beside;   // and of the picture
    };
    std::vector<Seen> seen_;  // the vertices of a model that reaches too far

    void look(const Shape& shape, const scene::Placement& placement);
    void cut(const Shape& shape, const scene::Placement& placement, const scene::Group& group, uint32_t firstFace, int faces);
    bool copyCut(Room& room, int texture, bool seeThrough);
    uint32_t* chipHeader(uint32_t* to, int triangles, int texture, bool isSeeThrough, bool leavesDepth) const;
};

// A whole scene out of a file
class Frame : public Pieces {
public:
    // "kept" is for what stays the same from frame to frame.
    Frame(const void* file, const Programs& programs, const Target& target, Room& kept);

    // The whole chain, from clearing the picture on. "room" has to last until it is drawn. Returns its first address, or 0
    // if there isn't enough room.
    uint32_t make(Room& room, const Choice& choice);

    bool isValid() const { return isValid_; }
    const scene::Header& header() const { return *header_; }
    template <typename Item>
    const Item* items(uint32_t at) const { return reinterpret_cast<const Item*>(file_ + at); }

private:
    const uint8_t* const file_;
    const scene::Header* const header_;
    bool isValid_ = false;
    std::vector<Built> built_;
    std::vector<Shape> shapes_;
};

} // namespace ps2

#endif
