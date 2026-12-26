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
    static std::unique_ptr<platform::Window> enter(int width, int height);  // null if that can't be done
    static void leave(std::unique_ptr<platform::Window>& window);  // which is gone then
    static bool isOn();
};

} // namespace rt4

#endif
