#include "rt4/GameCanvas.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

GameCanvas::GameCanvas(jvm::Ref<jext::java_awt_Component> component) {
    this->component = component;
}

GameCanvas::~GameCanvas() {
}

void GameCanvas::update(jvm::Ref<jext::java_awt_Graphics> graphics) {
    component->update(graphics);
}

void GameCanvas::paint(jvm::Ref<jext::java_awt_Graphics> graphics) {
    component->paint(graphics);
}

} // namespace rt4
