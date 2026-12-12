// rt4/CursorManager.java -> C++11. Hand-ported.
#include "rt4/CursorManager.h"

#include "platform/Platform.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- CursorManager ---------------------------------------------------------

// signlink!g.<init> ()V
CursorManager::CursorManager() {
    // Java: robot = new Robot() (it throws where there is no screen to move the pointer on, and
    // SignLink then has no CursorManager). The port moves the pointer through the platform layer.
    robot = jnew<jext::java_awt_Robot>();
}

CursorManager::~CursorManager() {
}

// signlink!g.a (BLjava/awt/Point;ILjava/awt/Component;I[I)V
void CursorManager::setCursor(jvm::Ref<jext::java_awt_Point> hotSpot, jint width, jvm::Ref<jext::java_awt_Component> component, jint height, jvm::JArray<jint> pixels) {
    if (pixels == nullptr) {
        component->setCursor(nullptr);
    } else {
        // Java: a TYPE_INT_ARGB BufferedImage of the pixels, made a custom cursor
        component->setCursor(pixels, width, height, hotSpot->x, hotSpot->y);
    }
}

// signlink!g.a (III)V
void CursorManager::setPosition(jint x, jint y) {
    // Java: robot.mouseMove(x, y)
    platform::mouseMoveGlobal(x, y);
}

// signlink!g.a (Ljava/awt/Component;IZ)V
void CursorManager::setComponent(jvm::Ref<jext::java_awt_Component> component, jboolean reset) {
    if (reset) {
        component = nullptr;
    } else if (component == nullptr) {
        throw jvm::NullPointerException();
    }
    if (component == this->component) {
        return;
    }
    if (this->component != nullptr) {
        this->component->setCursor(nullptr);
        this->component = nullptr;
    }
    if (component != nullptr) {
        // Java: a custom cursor of a blank 1x1 image, which hides the pointer over the component
        component->setCursor(JArray<jint>(1), 1, 1, 0, 0);
        this->component = component;
    }
}


} // namespace rt4
