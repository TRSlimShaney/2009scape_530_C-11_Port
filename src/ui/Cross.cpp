#include "ui/Cross.h"

#include "client/Client.h"
#include "graphics/Sprite.h"
#include "graphics/Sprites.h"
#include "ui/Mouse.h"

namespace rt4 {


void Cross::show(Type newType) {
    type = newType;
    milliseconds = 0;
    x = theClient().mouse.clickX;
    y = theClient().mouse.clickY;
}

void Cross::update() {
    if (type == NONE) return;
    milliseconds += 20;
    if (milliseconds >= 400) type = NONE;
}

void Cross::draw() {
    if (type == 1 || type == 2) theClient().sprites.crosses.at(milliseconds / 100 + (type - 1) * 4)->render(x - 8, y - 8);
}

} // namespace rt4
