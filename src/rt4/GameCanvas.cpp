// rt4/GameCanvas.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GameCanvas.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GameCanvas ------------------------------------------------------------

// client!tm.<init> (Ljava/awt/Component;)V
GameCanvas::GameCanvas(jvm::Ref<jext::java_awt_Component> component) {
    this->component = component;
}

GameCanvas::~GameCanvas() {
}

// client!tm.update (Ljava/awt/Graphics;)V
void GameCanvas::update(jvm::Ref<jext::java_awt_Graphics> graphics) {
    RT4_NOT_PORTED("GameCanvas.update(Graphics)");
    /* Java:
    {
        this.component.update(graphics);
    }
    */
}

// client!tm.paint (Ljava/awt/Graphics;)V
void GameCanvas::paint(jvm::Ref<jext::java_awt_Graphics> graphics) {
    RT4_NOT_PORTED("GameCanvas.paint(Graphics)");
    /* Java:
    {
        this.component.paint(graphics);
    }
    */
}


} // namespace rt4
