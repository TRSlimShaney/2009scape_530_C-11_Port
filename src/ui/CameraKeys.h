// Not in the original: W, A, S and D turn the camera, as the arrow keys do. A setting of the F10 menu.
#ifndef RT4_CAMERAKEYS_H
#define RT4_CAMERAKEYS_H

namespace rt4 {

class Client;
class Component;
class Text;

// The game has no key to begin a chat message: every letter goes into one. So with this on, the chat line has to be clicked first, and
// until then no letter gets there. Enter (which sends the message), Esc or a click on anything else ends that. What asks for a name or
// the like gets its letters without a click, as do Quick Chat, the world map's search, and other interfaces that wait for keys.
class CameraKeys {
    Client& client_;

public:
    explicit CameraKeys(Client& client) : client_(client) {}

    bool hasLetters() const { return hasLetters_; }
    void useLetters(bool letters);  // and keeps that
    void read();                    // what was kept

    // Each cycle of the game: before the interfaces have its keys, for each component that waits for keys, and after
    void begin();
    void waits(const Component& component, bool isClicked);
    void loop();

    bool isKept(const Component& component, int code, int character) const;  // a key that the component doesn't get
    Text shown(const Component& component, const Text& text) const;          // the chat line says whether it takes letters

private:
    bool isAsked() const;
    bool isChatClosed() const { return hasLetters_ && !isTyping_ && !isAsked(); }

    bool hasLetters_ = false;
    bool isTyping_ = false;     // a chat message
    bool isLineClicked_ = false, doOthersWait_ = false;  // in this cycle
    bool wasClosed_ = false;    // when the line was last drawn
};

} // namespace rt4

#endif
