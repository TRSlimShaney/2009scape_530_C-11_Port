#ifndef RT4_HINTARROW_H
#define RT4_HINTARROW_H

namespace rt4 {

// Points at someone or some place that the server wants the user to go to
struct HintArrow {
    enum Kind { NONE = 0, NPC = 1, TILE = 2, PLAYER = 10 };  // as the server numbers them

    int kind = NONE;
    int sprite = 0;
    int target = 0;  // the NPC or player
    int x = 0, y = 0;            // the tile, in the world
    int fineX = 0, fineY = 0;    // where on it, in 128ths
    int height = 0;              // above it, in half units
    int model = -1;  // of the arrow around the user that points there; -1 for none
};

} // namespace rt4

#endif
