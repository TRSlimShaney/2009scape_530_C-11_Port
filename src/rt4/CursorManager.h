// rt4/CursorManager.java -> C++11. Hand-ported.
#ifndef RT4_CURSORMANAGER_H
#define RT4_CURSORMANAGER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

// signlink!g
class CursorManager : public jvm::JObject {  // Java class
public:
    jvm::Ref<jext::java_awt_Component> component;  // signlink!g.b Ljava/awt/Component;
    jvm::Ref<jext::java_awt_Robot> robot;  // signlink!g.a Ljava/awt/Robot; (the pointer moves through the platform layer)

    CursorManager();  // signlink!g.<init> ()V
    virtual ~CursorManager();

    void setCursor(jvm::Ref<jext::java_awt_Point> hotSpot, jint width, jvm::Ref<jext::java_awt_Component> component, jint height, jvm::JArray<jint> pixels);  // signlink!g.a (BLjava/awt/Point;ILjava/awt/Component;I[I)V
    void setPosition(jint x, jint y);  // signlink!g.a (III)V
    void setComponent(jvm::Ref<jext::java_awt_Component> component, jboolean reset);  // signlink!g.a (Ljava/awt/Component;IZ)V
};

} // namespace rt4

#endif
