#include "ui/FullScreen.h"

#include <cstdlib>

#include "core/ThreadUtils.h"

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
    platform::setFullScreenWindow(nullptr);
    platform::DisplayModeInfo now;
    if (s_isOn && (!platform::currentDisplayMode(now) || !isEqual(now, s_previous))) return false;
    s_isOn = false;
    return true;
}

} // namespace

std::vector<platform::DisplayModeInfo> FullScreen::modes() {
    return platform::hasDisplay() ? platform::displayModes() : std::vector<platform::DisplayModeInfo>();
}

Ref<jext::java_awt_Frame> FullScreen::enter(int width, int height) {
    platform::DisplayModeInfo mode;
    if (!platform::hasDisplay() || !platform::currentDisplayMode(s_previous) || !chooseMode(width, height, mode)) return nullptr;
    const Ref<jext::java_awt_Frame> frame = makeRef<jext::java_awt_Frame>();
    s_isOn = true;
    try {
        frame->setResizable(false);
        frame->setUndecorated(true);
        platform::setFullScreenWindow(frame.get());
        platform::setDisplayMode(mode);
        return frame;
    } catch (const jvm::Exception&) {
        leave(frame);
        return nullptr;
    }
}

void FullScreen::leave(const Ref<jext::java_awt_Frame>& frame) {
    while (!giveBack()) ThreadUtils::sleep(100);
    frame->setVisible(false);
    frame->dispose();
}

bool FullScreen::isOn() { return s_isOn; }

} // namespace rt4
