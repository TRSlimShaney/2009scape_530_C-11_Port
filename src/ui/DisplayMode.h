#ifndef RT4_DISPLAYMODE_H
#define RT4_DISPLAYMODE_H

#include <memory>
#include <cstdint>
#include <vector>

#include "platform/Platform.h"

namespace rt4 {

class Client;

class DisplayMode {
    Client& client_;

public:
    explicit DisplayMode(Client& client);
    ~DisplayMode();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only DisplayMode.cpp knows

    // As the server and the scripts know them
    enum Mode { SD, HD_FIXED, HD_RESIZABLE, FULL_SCREEN };

    static const float EXPONENTS[4];  // of the brightness setting, from 1 on
    void useBrightness();  // that the settings ask for
    int getWindowMode();
    // width, height: for full screen. Falls back to another mode when it can't be done.
    void setWindowMode(bool replaceCanvas, int newMode, int width, int height);
    int64_t canvasReplaceTime = 0;  // when the window's new size is settled and needs that; 0 for never
    static const std::vector<platform::DisplayModeInfo>& fullScreenModes();  // that the game offers, from small to large

private:
    void change(bool replaceCanvas, int newMode, bool isRendererNew, int oldMode, int width, int height);
};

} // namespace rt4

#endif
