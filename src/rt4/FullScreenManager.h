#ifndef RT4_FULLSCREENMANAGER_H
#define RT4_FULLSCREENMANAGER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class FullScreenManager : public jvm::JObject {
public:
    jvm::Ref<jext::java_awt_DisplayMode> previousDisplayMode;
    jvm::Ref<jext::java_awt_GraphicsDevice> device;

    FullScreenManager();
    virtual ~FullScreenManager();

    void setFullScreenWindow(jvm::Ref<jext::java_awt_Frame> frame);
    void enter(int refreshRate, int bitDepth, int height, jvm::Ref<jext::java_awt_Frame> frame, int width);
    jvm::JArray<int> getDisplayModes();
    void exit();
};

} // namespace rt4

#endif
