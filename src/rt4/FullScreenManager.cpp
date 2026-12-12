// rt4/FullScreenManager.java -> C++11. Hand-ported.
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

// ---- FullScreenManager -----------------------------------------------------

// signlink!e.<init> ()V
FullScreenManager::FullScreenManager() {
    // Java: the default screen device, or the first that supports full screen; none: throw.
    // SDL puts a window full screen on any display, and the port uses the first.
    if (!platform::hasDisplay()) {
        throw jvm::Exception();
    }
    this->device = jnew<jext::java_awt_GraphicsDevice>();
}

FullScreenManager::~FullScreenManager() {
}

// signlink!e.a (Ljava/awt/Frame;B)V
void FullScreenManager::setFullScreenWindow(jvm::Ref<jext::java_awt_Frame> frame) {
    // Java also clears Win32GraphicsDevice.valid around the call (an AWT workaround, through
    // reflection); SDL needs none.
    platform::setFullScreenWindow(frame.get());
}

// signlink!e.a (IIIILjava/awt/Frame;I)V
void FullScreenManager::enter(jint refreshRate, jint bitDepth, jint height, jvm::Ref<jext::java_awt_Frame> frame, jint width) {
    platform::DisplayModeInfo current;
    if (!platform::currentDisplayMode(current)) {
        throw jvm::NullPointerException();
    }
    Ref<Mode> previous = jnew<Mode>(current);
    this->previousDisplayMode = previous;
    frame->setUndecorated(true);
    // Java: frame.enableInputMethods(false) (no input methods here)
    this->setFullScreenWindow(frame);
    if (refreshRate == 0) {
        jint previousRefreshRate = previous->info.refreshRate;
        std::vector<platform::DisplayModeInfo> displayModes = platform::displayModes();
        jboolean foundMode = false;
        for (size_t i = 0; i < displayModes.size(); i++) {
            if (displayModes[i].width == width && displayModes[i].height == height && bitDepth == displayModes[i].bitDepth) {
                jint r = displayModes[i].refreshRate;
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

// signlink!e.a (Z)[I
jvm::JArray<jint> FullScreenManager::getDisplayModes() {
    std::vector<platform::DisplayModeInfo> displayModes = platform::displayModes();
    JArray<jint> result = JArray<jint>((jint)displayModes.size() << 2);
    for (jint i = 0; i < (jint)displayModes.size(); i++) {
        result[i << 2] = displayModes[i].width;
        result[(i << 2) + 1] = displayModes[i].height;
        result[(i << 2) + 2] = displayModes[i].bitDepth;
        result[(i << 2) + 3] = displayModes[i].refreshRate;
    }
    return result;
}

// signlink!e.a (I)V
void FullScreenManager::exit() {
    // Java sets the previous mode back before leaving full screen. SDL gives the display back its
    // desktop mode when the window leaves full screen, so the check follows that.
    Ref<Mode> previous = jvm::jcast<Mode>(this->previousDisplayMode);
    this->setFullScreenWindow(nullptr);
    if (previous != nullptr) {
        platform::DisplayModeInfo now;
        if (!platform::currentDisplayMode(now) || !previous->equals(now)) {
            throw jvm::RuntimeException("Did not return to correct resolution!");
        }
        this->previousDisplayMode = nullptr;
    }
}


} // namespace rt4
