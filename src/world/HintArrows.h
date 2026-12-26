#ifndef RT4_HINTARROWS_H
#define RT4_HINTARROWS_H

#include "core/Object.h"

namespace rt4 {

class Model;

// The arrows on the ground around the player, towards marked places
class HintArrows {
public:
    static void clean();
    static void removeOld();
    static void clear();
    // Turned by the angle, and on the ground around x, y, where the body stands at the height; may be null
    static Ref<Model> make(int modelId, int angle, int x, int y, int height, Model& body);
};

} // namespace rt4

#endif
