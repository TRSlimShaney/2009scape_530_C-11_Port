// rt4/FullScreenManager.java -> C++11. Hand-ported.
#ifndef RT4_FULLSCREENMANAGER_H
#define RT4_FULLSCREENMANAGER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

// signlink!e
class FullScreenManager : public jvm::JObject {  // Java class
public:
    jvm::Ref<jext::java_awt_DisplayMode> previousDisplayMode;  // signlink!e.b Ljava/awt/DisplayMode;
    jvm::Ref<jext::java_awt_GraphicsDevice> device;  // signlink!e.a Ljava/awt/GraphicsDevice;

    FullScreenManager();  // signlink!e.<init> ()V
    virtual ~FullScreenManager();

    void setFullScreenWindow(jvm::Ref<jext::java_awt_Frame> frame);  // signlink!e.a (Ljava/awt/Frame;B)V
    void enter(jint refreshRate, jint bitDepth, jint height, jvm::Ref<jext::java_awt_Frame> frame, jint width);  // signlink!e.a (IIIILjava/awt/Frame;I)V
    jvm::JArray<jint> getDisplayModes();  // signlink!e.a (Z)[I
    void exit();  // signlink!e.a (I)V
};

} // namespace rt4

#endif
