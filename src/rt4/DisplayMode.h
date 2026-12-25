#ifndef RT4_DISPLAYMODE_H
#define RT4_DISPLAYMODE_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class SignLink;

class DisplayMode : public jvm::JObject {
public:
    static jvm::JArray<jvm::Ref<DisplayMode> > cachedDisplayModes;
    static bool start_GLRenderer;
    static bool resizable;
    static int64_t canvasReplaceTime;
    int width{};
    int refreshRate{};
    int height{};
    int bitDepth{};
    static bool resizableSD;

    DisplayMode();
    virtual ~DisplayMode();

    static void exitFullScreen(jvm::Ref<jext::java_awt_Frame> frame, jvm::Ref<SignLink> signLink);
    static void setWindowMode(bool replaceCanvas, int newMode, int width, int height);
    static int getWindowMode();
    static void setWindowMode(bool replaceCanvas, int newMode, bool useHD, int currentMode, int width, int height);
    static jvm::JArray<jvm::Ref<DisplayMode> > getDisplayModes();
    static jvm::JArray<jvm::Ref<DisplayMode> > getAvailableDisplayModes(jvm::Ref<SignLink> signLink);
    static jvm::Ref<jext::java_awt_Frame> createFullScreenFrame(int bitDepth, int height, int width, jvm::Ref<SignLink> signLink);
};

} // namespace rt4

#endif
