#include "ui/FullScreen.h"

#include <cstdlib>

namespace rt4 {

namespace {

bool isEqual(const platform::DisplayModeInfo& a, const platform::DisplayModeInfo& b) {
    return a.width == b.width && a.height == b.height && a.bitDepth == b.bitDepth && a.refreshRate == b.refreshRate;
}

} // namespace

struct FullScreen::Hidden {
    bool isOn = false;
    platform::DisplayModeInfo previous;  // of the display, before
};

namespace {

typedef FullScreen::Hidden Hidden;

// The most colours, and then the refresh rate that is nearest to the present one
bool chooseMode(Hidden& my, int width, int height, platform::DisplayModeInfo& chosen) {
    const auto difference = [&my](const platform::DisplayModeInfo& mode) { return std::abs(mode.refreshRate - my.previous.refreshRate); };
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
bool giveBack(Hidden& my) {
    platform::endFullScreen();
    platform::DisplayModeInfo now;
    if (my.isOn && (!platform::currentDisplayMode(now) || !isEqual(now, my.previous))) return false;
    my.isOn = false;
    return true;
}

} // namespace

FullScreen::FullScreen() : hidden(new Hidden()) {}
FullScreen::~FullScreen() = default;

std::unique_ptr<platform::Window> FullScreen::enter(int width, int height) {
    Hidden& my = *hidden;
    platform::DisplayModeInfo mode;
    if (!platform::currentDisplayMode(my.previous) || !chooseMode(my, width, height, mode)) return nullptr;
    std::unique_ptr<platform::Window> window(new platform::Window());
    my.isOn = true;
    if (!window->fillDisplay(mode)) leave(window);
    return window;
}

void FullScreen::leave(std::unique_ptr<platform::Window>& window) {
    Hidden& my = *hidden;
    while (!giveBack(my)) platform::sleep(100);
    window.reset();
}

bool FullScreen::isOn() { Hidden& my = *hidden; return my.isOn; }

} // namespace rt4
