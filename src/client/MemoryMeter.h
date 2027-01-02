// Not in the original: the memory that the client would need on a console, against what one has (ConsoleProfile). It is
// shown with the frame rate and printed every ten seconds.
#ifndef RT4_MEMORYMETER_H
#define RT4_MEMORYMETER_H

#include <cstdint>

namespace rt4 {

class Client;

class MemoryMeter {
    Client& client_;

public:
    explicit MemoryMeter(Client& client) : client_(client) {}

    struct Use {  // in bytes
        int64_t own = 0;       // the client's objects
        int64_t textures = 0;  // with the interfaces' pictures and fonts
        int64_t geometry = 0;
        int64_t screen = 0;    // two pictures and the depths
        int64_t total() const { return own + textures + geometry + screen; }
    };
    Use now() const;
    int64_t trimAt = 0;  // when Caches::keepSmall next does something
    int64_t peak = 0;  // the largest total so far, also between frames
    static int64_t room();
    // False if there is too little left to make the model of a player or NPC, and a console would run out. It is asked for
    // again in the next frame; meanwhile PlayerLimit and NpcLimit make room.
    bool hasRoomForModel();
    // For what only saves reading it again. It goes before anything that shows does.
    bool hasRoomToKeep(int bytes) const;
    bool isAlmostFull() const;  // so that what is farther away than needed had better go
    static int64_t kept();  // of the room, for new animations and what is only needed for a moment
    void frame();

private:
    int64_t reportAt_ = 0;
    int waited_ = 0;  // times that there was no room, since the last report
};

} // namespace rt4

#endif
