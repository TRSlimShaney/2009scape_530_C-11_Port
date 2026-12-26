#ifndef RT4_DISPLAYMODE_H
#define RT4_DISPLAYMODE_H

#include <cstdint>
#include <vector>

#include "platform/Platform.h"

namespace rt4 {

class DisplayMode {
public:
    // As the server and the scripts know them
    enum Mode { SD, HD_FIXED, HD_RESIZABLE, FULL_SCREEN };

    static void useBrightness();  // that the settings ask for
    static int getWindowMode();
    // width, height: for full screen. Falls back to another mode when it can't be done.
    static void setWindowMode(bool replaceCanvas, int newMode, int width, int height);
    static int64_t canvasReplaceTime;  // when the window's new size is settled and needs that; 0 for never
    static const std::vector<platform::DisplayModeInfo>& fullScreenModes();  // that the game offers, from small to large

private:
    static void change(bool replaceCanvas, int newMode, bool isRendererNew, int oldMode, int width, int height);
};

} // namespace rt4

#endif
