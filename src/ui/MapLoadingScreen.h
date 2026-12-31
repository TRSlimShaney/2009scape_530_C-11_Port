// Not in the original: what a console shows while it loads a map, which can take it seconds. First a small box, as most
// loads are short; if it takes longer, the last picture is darkened, with a bar on it that moves.
#ifndef RT4_MAPLOADINGSCREEN_H
#define RT4_MAPLOADINGSCREEN_H

#include <cstdint>

#include "core/Object.h"

namespace rt4 {

class Client;
class Font;

class MapLoadingScreen {
    Client& client_;

public:
    explicit MapLoadingScreen(Client& client);
    ~MapLoadingScreen();

    bool isUsed() const;  // or the original's box in the corner is
    void begin();
    void draw();                  // the small box, unless the large one is there; shown with the next frame
    void progress(double part);   // from 0 to 1. Shows it at once, if it is time to
    void end();

private:
    int64_t begun_ = 0, shownAt_ = 0;
    int percent_ = 0, shown_ = 0;
    bool isOpen_ = false;
    Ref<Font> font_;  // while it is open

    int top() const;
    void drawBox();
};

} // namespace rt4

#endif
