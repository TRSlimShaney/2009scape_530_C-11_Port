// Not in the original: W, A, S and D turn the camera, as the arrow keys do. A setting of the F10 menu.
#ifndef RT4_CAMERAKEYS_H
#define RT4_CAMERAKEYS_H

namespace rt4 {

class Client;

// The game has no key to begin a chat message: every letter goes into one. So with this on, these four only do while something is
// being typed: when a message has begun (with another letter, or with Enter), when the game asks for a name or the like, in Quick
// Chat, and in the world map, whose search takes letters at any time. Enter alone opens Quick Chat; here it takes a second one.
class CameraKeys {
    Client& client_;

public:
    explicit CameraKeys(Client& client) : client_(client) {}

    bool hasLetters() const { return hasLetters_; }
    void useLetters(bool letters);  // and keeps that
    void read();                    // what was kept
    void begin();                   // each cycle of the game, before the interfaces have its keys
    void loop();                    // and after

private:
    bool isAsked() const;

    bool hasLetters_ = false;
    bool isBegun_ = false;    // by Enter
    bool hasBegun_ = false;   // just in the cycle before
    bool wasTyping_ = false;  // in the cycle before
};

} // namespace rt4

#endif
