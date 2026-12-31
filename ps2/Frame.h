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

class Frame {
public:
    // "kept" is for what stays the same from frame to frame.
    Frame(const void* file, const Programs& programs, const Target& target, Room& kept);

    struct Choice {
        int picturePage = 0;      // where it is drawn, in 2048 words
        bool onlyMoving = false;  // leaves out all but the models that move
        bool fills = true;        // or the chip gets every triangle, but only a single pixel of the picture may change
        bool waits = false;       // the unit's input waits before each batch until the chip has all of the one before
        bool cutsOff = true;      // or the models that the processor has to turn are left out
    };
    // The whole chain, from clearing the picture on. "room" has to last until it is drawn. Returns its first address, or 0
    // if there isn't enough room.
    uint32_t make(Room& room, const Choice& choice);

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
    bool isValid() const { return isValid_; }
    const scene::Header& header() const { return *header_; }
    template <typename Item>
    const Item* items(uint32_t at) const { return reinterpret_cast<const Item*>(file_ + at); }

private:
    const uint8_t* const file_;
    const scene::Header* const header_;
    const Programs programs_;
    const Target target_;
    bool isValid_ = false;
    float scaleX_ = 1, scaleY_ = 1, middleX_ = 0, middleY_ = 0;  // from the file's picture to the chip's places

    // Of each shape. One that moves only gets its corners anew in every frame, not its colors, and what is seen through as
    // a whole, which is little.
    struct Built {
        std::vector<Batch> batches, seeThrough;
        std::vector<uint16_t> corners;  // which of the shape's each batch takes, one batch after the other
        bool isMade = false;
    };
    std::vector<Built> built_;
    std::vector<Batch> anew_;
    std::vector<scene::Corner> cut_;
    struct Seen {
        float x, y, z;    // before the camera
        uint8_t tooFar;   // a bit for each side where it reaches out of what the chip knows, or is too close
        uint8_t beside;   // and of the picture
    };
    std::vector<Seen> seen_;  // the vertices of a model that reaches too far
    bool waits_ = false, cutsOff_ = true;  // of Choice

    bool buildShared(const scene::Shape& shape, bool moves, Room& room, Built& to) const;
    bool buildSeeThrough(const scene::Shape& shape, Room& room, std::vector<Batch>& to) const;
    bool place(Room& room, const scene::Placement& placement, bool seeThrough);
    bool reachesTooFar(const scene::Placement& placement) const;
    void look(const scene::Placement& placement);
    void cut(const scene::Placement& placement, const scene::Group& group, uint32_t firstFace, int faces);
    bool copyCut(Room& room, int texture, bool seeThrough);
    bool copy(Room& room, const scene::Corner* corners, int triangles, int texture, bool isSeeThrough, bool leavesDepth) const;
    uint32_t* chipHeader(uint32_t* to, int triangles, int texture, bool isSeeThrough, bool leavesDepth) const;
    bool copyRegisters(Room& room, const uint64_t (*registers)[2], int count) const;
};

} // namespace ps2

#endif
