#ifndef RT4_FLAMES_H
#define RT4_FLAMES_H

#include <memory>

#include "core/Object.h"

namespace rt4 {

class Client;
class Js5;

// The fire on both sides of the title screen, with a rune in it now and then (software renderer only)
class Flames {
    Client& client_;

public:
    explicit Flames(Client& client);
    ~Flames();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Flames.cpp knows

    void init(Js5& archive);
    bool isReady(Js5& archive);
    void load(Js5& archive);
    void unload();  // not in the original
    void update();
    void render(int x, int y);
};

} // namespace rt4

#endif
