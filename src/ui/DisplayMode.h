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
    // Whether the scene is as in HD: below the interfaces, and seen from farther away in a large window
    bool hasHdView();
    // Not in the original: standard detail with the interfaces of a resizable window, if the player chose it. The login screen
    // stays SD's. To the server and the scripts it is HD_RESIZABLE, which the interfaces are chosen by.
    bool isSdResizable();
    void chooseSdResizable(bool resizable);  // before setWindowMode(SD)
    int rendererMode();  // as getWindowMode, but SD for all that the software renderer draws
    int modeInGame();  // getWindowMode, but on the login screen already that of the game
    // width, height: for full screen. Falls back to another mode when it can't be done.
    void setWindowMode(bool replaceCanvas, int newMode, int width, int height);
    int64_t canvasReplaceTime = 0;  // when the window's new size is settled and needs that; 0 for never
    static const std::vector<platform::DisplayModeInfo>& fullScreenModes();  // that the game offers, from small to large

private:
    void change(bool replaceCanvas, int newMode, bool isRendererNew, int oldMode, int width, int height);
};

} // namespace rt4

#endif
