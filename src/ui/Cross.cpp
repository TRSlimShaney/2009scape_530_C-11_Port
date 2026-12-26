#include "ui/Cross.h"

#include "graphics/Sprite.h"
#include "graphics/Sprites.h"

namespace rt4 {

int Cross::type = 0;
int Cross::milliseconds = 0;
int Cross::x = 0;
int Cross::y = 0;

void Cross::draw() {
    if (type == 1 || type == 2) Sprites::crosses[milliseconds / 100 + (type - 1) * 4]->render(x - 8, y - 8);
}

} // namespace rt4
