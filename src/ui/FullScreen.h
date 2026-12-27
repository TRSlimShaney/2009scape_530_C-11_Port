#ifndef RT4_FULLSCREEN_H
#define RT4_FULLSCREEN_H

#include <memory>
#include <vector>

#include "platform/Platform.h"
#include "platform/Window.h"

namespace rt4 {

// The whole display for a window of its own.
class FullScreen {
public:
    FullScreen();
    ~FullScreen();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only FullScreen.cpp knows

    std::unique_ptr<platform::Window> enter(int width, int height);  // null if that can't be done
    void leave(std::unique_ptr<platform::Window>& window);  // which is gone then
    bool isOn();
};

} // namespace rt4

#endif
