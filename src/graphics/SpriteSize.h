#ifndef RT4_SPRITESIZE_H
#define RT4_SPRITESIZE_H

namespace rt4 {

// The size of a sprite, and where its pixels are in it: a sprite is often a small picture somewhere in
// a larger empty box.
struct SpriteSize {
    int innerWidth = 0, innerHeight = 0;  // the box
    int xOffset = 0, yOffset = 0;         // the pixels in the box
    int width = 0, height = 0;            // the pixels

    // The pixels' place on the screen when the box is stretched to boxWidth and boxHeight at x, y
    struct Stretched {
        int x, y, width, height;
        int sourceX, sourceY;  // of the first pixel, 16.16
        int stepX, stepY;      // from one pixel to the next, 16.16
    };
    Stretched stretch(int x, int y, int boxWidth, int boxHeight) const;
};

} // namespace rt4

#endif
