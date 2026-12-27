#include "ui/ComponentAssets.h"

#include "graphics/Font.h"
#include "graphics/Model.h"
#include "graphics/Sprite.h"

namespace rt4 {

ComponentAssets::ComponentAssets() = default;
ComponentAssets::~ComponentAssets() = default;

void ComponentAssets::clean() {
    sprites.clean(50);
    models.clean(50);
    fonts.clean(50);
}

void ComponentAssets::clear() {
    sprites.clear();
    models.clear();
    fonts.clear();
}

void ComponentAssets::removeOld() {
    sprites.removeOld();
    models.removeOld();
    fonts.removeOld();
}

} // namespace rt4
