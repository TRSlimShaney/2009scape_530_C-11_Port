#ifndef RT4_HINTARROWS_H
#define RT4_HINTARROWS_H

#include <memory>

#include "core/Object.h"

namespace rt4 {

class Client;
class Model;

// The arrows on the ground around the player, towards marked places
class HintArrows {
    Client& client_;

public:
    explicit HintArrows(Client& client);
    ~HintArrows();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only HintArrows.cpp knows

    void clean();
    void removeOld();
    void clear();
    // Turned by the angle, and on the ground around x, y, where the body stands at the height; may be null
    Ref<Model> make(int modelId, int angle, int x, int y, int height, Model& body);
};

} // namespace rt4

#endif
