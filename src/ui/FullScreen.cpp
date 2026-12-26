#include "ui/FullScreen.h"

#include <cstdlib>

namespace rt4 {

namespace {

bool s_isOn = false;
platform::DisplayModeInfo s_previous;  // of the display, before

bool isEqual(const platform::DisplayModeInfo& a, const platform::DisplayModeInfo& b) {
    return a.width == b.width && a.height == b.height && a.bitDepth == b.bitDepth && a.refreshRate == b.refreshRate;
}

// The most colours, and then the refresh rate that is nearest to the present one
bool chooseMode(int width, int height, platform::DisplayModeInfo& chosen) {
    const auto difference = [](const platform::DisplayModeInfo& mode) { return std::abs(mode.refreshRate - s_previous.refreshRate); };
    bool isFound = false;
    for (const platform::DisplayModeInfo& mode : platform::displayModes()) {
        if (mode.width != width || mode.height != height) continue;
        if (isFound && (mode.bitDepth < chosen.bitDepth || (mode.bitDepth == chosen.bitDepth && difference(mode) >= difference(chosen)))) continue;
        chosen = mode;
        isFound = true;
    }
    return isFound;
}

// The display gets its previous mode back with that. False if it hasn't yet.
bool giveBack() {
    platform::endFullScreen();
    platform::DisplayModeInfo now;
    if (s_isOn && (!platform::currentDisplayMode(now) || !isEqual(now, s_previous))) return false;
    s_isOn = false;
    return true;
}

} // namespace

std::unique_ptr<platform::Window> FullScreen::enter(int width, int height) {
    platform::DisplayModeInfo mode;
    if (!platform::currentDisplayMode(s_previous) || !chooseMode(width, height, mode)) return nullptr;
    std::unique_ptr<platform::Window> window(new platform::Window());
    s_isOn = true;
    if (!window->fillDisplay(mode)) leave(window);
    return window;
}

void FullScreen::leave(std::unique_ptr<platform::Window>& window) {
    while (!giveBack()) platform::sleep(100);
    window.reset();
}

bool FullScreen::isOn() { return s_isOn; }

} // namespace rt4
