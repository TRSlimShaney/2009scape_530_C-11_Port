#ifndef RT4_DELAYEDSTATECHANGE_H
#define RT4_DELAYEDSTATECHANGE_H

#include <memory>

#include "core/Text.h"

namespace rt4 {

class Client;

// What the server changes about the interfaces and the client's variables. A script may have changed
// the same thing just before, on its own: then the server's change waits, so that an answer to
// something older doesn't undo it for a moment.
class DelayedStateChange {
    Client& client_;

public:
    explicit DelayedStateChange(Client& client);
    ~DelayedStateChange();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only DelayedStateChange.cpp knows

    enum Kind {        // with what fromServer takes:
        VARC,          // value
        VARC_STRING,   // text
        TEXT,          // text
        MODEL,         // kind of model, frame, model
        ANIMATION,     // animation
        COLOR,         // 15-bit colour
        HIDDEN,        // 1 or 0
        VIEW,          // x angle, y angle, zoom
        OBJECT,        // object, count
        MODEL_OFFSET,  // x, y, z
        POSITION,      // x, y
        SCROLL,        // position
        ROTATION       // speed
    };

    void clear();
    void fromServer(Kind kind, int id, int first, int second = 0, int third = 0);
    void fromServer(Kind kind, int id, const Text& text);
    void fromClient(Kind kind, int id);  // a script has just changed that itself

    void applyAll();  // those whose time has come
};

} // namespace rt4

#endif
