#ifndef RT4_OBJPICTURE_H
#define RT4_OBJPICTURE_H

#include "core/Object.h"

namespace rt4 {

class Client;
class Sprite;

// The picture of an item in an interface.
class ObjPicture {
public:
    enum Outline { NONE, BLACK, WHITE };  // white has the black one inside
    static constexpr int WIDTH = 36, HEIGHT = 32;

    // With the count drawn in it, if it says so and there is more than one. shadow: its colour, or 0.
    // Null as long as something isn't loaded.
    static Ref<Sprite> get(Client& client, int outline, int obj, bool showsCount, int count, int shadow);
};

} // namespace rt4

#endif
