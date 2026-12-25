#include "rt4/FullScreenManager.h"

#include <cstdlib>
#include <vector>
#include "platform/Platform.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

namespace {
// java.awt.DisplayMode
class Mode : public jext::java_awt_DisplayMode {
public:
    explicit Mode(const platform::DisplayModeInfo& info) : info(info) {}
    platform::DisplayModeInfo info;
    bool equals(const platform::DisplayModeInfo& o) const {
        return info.width == o.width && info.height == o.height && info.bitDepth == o.bitDepth && info.refreshRate == o.refreshRate;
    }
};
}

FullScreenManager::FullScreenManager() {
    // Java: the default screen device, or the first that supports full screen; none: throw.
    // SDL puts a window full screen on any display, and the port uses the first.
    if (!platform::hasDisplay()) {
        throw jvm::Exception();
    }
    device = jnew<jext::java_awt_GraphicsDevice>();
}

FullScreenManager::~FullScreenManager() {
}

void FullScreenManager::setFullScreenWindow(jvm::Ref<jext::java_awt_Frame> frame) {
    // Java also clears Win32GraphicsDevice.valid around the call (an AWT workaround, through
    // reflection); SDL needs none.
    platform::setFullScreenWindow(frame.get());
}

void FullScreenManager::enter(int refreshRate, int bitDepth, int height, jvm::Ref<jext::java_awt_Frame> frame, int width) {
    platform::DisplayModeInfo current;
    if (!platform::currentDisplayMode(current)) {
        throw jvm::NullPointerException();
    }
    Ref<Mode> previous = jnew<Mode>(current);
    previousDisplayMode = previous;
    frame->setUndecorated(true);
    // Java: frame.enableInputMethods(false) (no input methods here)
    setFullScreenWindow(frame);
    if (refreshRate == 0) {
        int previousRefreshRate = previous->info.refreshRate;
        std::vector<platform::DisplayModeInfo> displayModes = platform::displayModes();
        bool foundMode = false;
        for (size_t i = 0; i < displayModes.size(); i++) {
            if (displayModes[i].width == width && displayModes[i].height == height && bitDepth == displayModes[i].bitDepth) {
                int r = displayModes[i].refreshRate;
                if (!foundMode || std::abs(r - previousRefreshRate) < std::abs(refreshRate - previousRefreshRate)) {
                    foundMode = true;
                    refreshRate = r;
                }
            }
        }
        if (!foundMode) {
            refreshRate = previousRefreshRate;
        }
    }
    platform::setDisplayMode(platform::DisplayModeInfo{width, height, bitDepth, refreshRate});
}

jvm::JArray<int> FullScreenManager::getDisplayModes() {
    std::vector<platform::DisplayModeInfo> displayModes = platform::displayModes();
    JArray<int> result = JArray<int>((int)displayModes.size() << 2);
    for (int i = 0; i < (int)displayModes.size(); i++) {
        result[i << 2] = displayModes[i].width;
        result[(i << 2) + 1] = displayModes[i].height;
        result[(i << 2) + 2] = displayModes[i].bitDepth;
        result[(i << 2) + 3] = displayModes[i].refreshRate;
    }
    return result;
}

void FullScreenManager::exit() {
    // Java sets the previous mode back before leaving full screen. SDL gives the display back its
    // desktop mode when the window leaves full screen, so the check follows that.
    Ref<Mode> previous = jvm::jcast<Mode>(previousDisplayMode);
    setFullScreenWindow(nullptr);
    if (previous != nullptr) {
        platform::DisplayModeInfo now;
        if (!platform::currentDisplayMode(now) || !previous->equals(now)) {
            throw jvm::RuntimeException("Did not return to correct resolution!");
        }
        previousDisplayMode = nullptr;
    }
}

} // namespace rt4
