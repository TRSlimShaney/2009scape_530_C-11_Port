#include "client/GameCanvas.h"

#include "jvm/JavaExternals.h"

namespace rt4 {

GameCanvas::GameCanvas(Ref<jext::java_awt_Component> component) {
    this->component = component;
}

GameCanvas::~GameCanvas() = default;

void GameCanvas::update(Ref<jext::java_awt_Graphics> graphics) {
    component->update(graphics);
}

void GameCanvas::paint(Ref<jext::java_awt_Graphics> graphics) {
    component->paint(graphics);
}

} // namespace rt4
