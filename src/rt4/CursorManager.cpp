// rt4/CursorManager.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/CursorManager.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- CursorManager ---------------------------------------------------------

// signlink!g.<init> ()V
CursorManager::CursorManager() {
    RT4_NOT_PORTED("CursorManager.<init>()");
    /* Java field initializers (run after super(), before the body):
    robot = new Robot();
    */
    /* Java:
    {
    }
    */
}

CursorManager::~CursorManager() {
}

// signlink!g.a (BLjava/awt/Point;ILjava/awt/Component;I[I)V
void CursorManager::setCursor(jvm::Ref<jext::java_awt_Point> hotSpot, jint width, jvm::Ref<jext::java_awt_Component> component, jint height, jvm::JArray<jint> pixels) {
    RT4_NOT_PORTED("CursorManager.setCursor(Point, int, Component, int, int[])");
    /* Java:
    {
        if (pixels == null) {
            component.setCursor(null);
        } else {
            BufferedImage image = new BufferedImage(width, height, BufferedImage.TYPE_INT_ARGB);
            image.setRGB(0, 0, width, height, pixels, 0, width);
            component.setCursor(component.getToolkit().createCustomCursor(image, hotSpot, null));
        }
    }
    */
}

// signlink!g.a (III)V
void CursorManager::setPosition(jint x, jint y) {
    RT4_NOT_PORTED("CursorManager.setPosition(int, int)");
    /* Java:
    {
        this.robot.mouseMove(x, y);
    }
    */
}

// signlink!g.a (Ljava/awt/Component;IZ)V
void CursorManager::setComponent(jvm::Ref<jext::java_awt_Component> component, jboolean reset) {
    RT4_NOT_PORTED("CursorManager.setComponent(Component, boolean)");
    /* Java:
    {
        if (reset) {
            component = null;
        } else if (component == null) {
            throw new NullPointerException();
        }
        if (component == this.component) {
            return;
        }
        if (this.component != null) {
            this.component.setCursor(null);
            this.component = null;
        }
        if (component != null) {
            component.setCursor(component.getToolkit().createCustomCursor(new BufferedImage(1, 1, BufferedImage.TYPE_INT_ARGB), new Point(0, 0), null));
            this.component = component;
        }
    }
    */
}


} // namespace rt4
