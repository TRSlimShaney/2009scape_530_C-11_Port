#ifndef RT4_DISPLAYMODE_H
#define RT4_DISPLAYMODE_H

#include <cstdint>
#include <vector>

#include "platform/Platform.h"

namespace rt4 {

class DisplayMode {
public:
    static bool start_GLRenderer;
    static bool resizable;
    static int64_t canvasReplaceTime;
    static bool resizableSD;

    static void setWindowMode(bool replaceCanvas, int newMode, int width, int height);
    static int getWindowMode();
    static void setWindowMode(bool replaceCanvas, int newMode, bool useHD, int currentMode, int width, int height);
    static const std::vector<platform::DisplayModeInfo>& fullScreenModes();  // that the game offers, from small to large
};

} // namespace rt4

#endif
