#include "rt4/CursorManager.h"

#include "platform/Platform.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

CursorManager::CursorManager() {
    // Java: robot = new Robot() (it throws where there is no screen to move the pointer on, and
    // SignLink then has no CursorManager). The port moves the pointer through the platform layer.
    robot = jnew<jext::java_awt_Robot>();
}

CursorManager::~CursorManager() {
}

void CursorManager::setCursor(jvm::Ref<jext::java_awt_Point> hotSpot, int width, jvm::Ref<jext::java_awt_Component> component, int height, jvm::JArray<int> pixels) {
    if (pixels == nullptr) {
        component->setCursor(nullptr);
    } else {
        // Java: a TYPE_INT_ARGB BufferedImage of the pixels, made a custom cursor
        component->setCursor(pixels, width, height, hotSpot->x, hotSpot->y);
    }
}

void CursorManager::setPosition(int x, int y) {
    // Java: robot.mouseMove(x, y)
    platform::mouseMoveGlobal(x, y);
}

void CursorManager::setComponent(jvm::Ref<jext::java_awt_Component> component, bool reset) {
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
        component->setCursor(JArray<int>(1), 1, 1, 0, 0);
        this->component = component;
    }
}

} // namespace rt4
