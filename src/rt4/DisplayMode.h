#ifndef RT4_DISPLAYMODE_H
#define RT4_DISPLAYMODE_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class SignLink;

class DisplayMode : public jvm::JObject {
public:
    static JArray<Ref<DisplayMode>> cachedDisplayModes;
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

    static void exitFullScreen(Ref<jext::java_awt_Frame> frame, Ref<SignLink> signLink);
    static void setWindowMode(bool replaceCanvas, int newMode, int width, int height);
    static int getWindowMode();
    static void setWindowMode(bool replaceCanvas, int newMode, bool useHD, int currentMode, int width, int height);
    static JArray<Ref<DisplayMode>> getDisplayModes();
    static JArray<Ref<DisplayMode>> getAvailableDisplayModes(Ref<SignLink> signLink);
    static Ref<jext::java_awt_Frame> createFullScreenFrame(int bitDepth, int height, int width, Ref<SignLink> signLink);
};

} // namespace rt4

#endif
