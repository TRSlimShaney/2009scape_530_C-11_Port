// See PadDraw.h.
#include "gamepad/PadDraw.h"

#include "client/Client.h"
#include <algorithm>
#include "core/Text.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "ui/InterfaceList.h"
#include "ui/ScreenAreas.h"

namespace rt4 {

using platform::Gamepad;

constexpr int PadDraw::HEIGHT;

void PadDraw::fill(Client& client, int x, int y, int width, int height, int colour, int alpha) {
    Raster::fillRectAlpha(client, x, y, width, height, colour, alpha);
}

void PadDraw::frame(Client& client, int x, int y, int width, int height, int colour) {
    Raster::drawRect(client, x, y, width, height, colour);
}

void PadDraw::line(Client& client, int x1, int y1, int x2, int y2, int colour) {
    Raster::drawLine(client, x1, y1, x2, y2, colour);
}

void PadDraw::text(Client& client, const Text& s, int x, int y, int colour, bool shadow) {
    client.fonts.b12Full->renderLeft(client, s, x, y + 13, colour, shadow ? 0 : -1);
}

int PadDraw::textWidth(Client& client, const Text& s) { return client.fonts.b12Full->getStringWidth(s); }

namespace {

Text nameOf(Gamepad::Button button) { return Text(Gamepad::nameOf(button)); }

} // namespace

int PadDraw::buttonWidth(Client& client, Gamepad::Button button) { return std::max<int>(HEIGHT, textWidth(client, nameOf(button)) + 8); }

int PadDraw::button(Client& client, Gamepad::Button button, int x, int y) {
    int colour = 0xE8E8E8;
    const Gamepad::Button shown = Gamepad::shown(button);
    if (shown == Gamepad::A) colour = 0x6FD36F;
    if (shown == Gamepad::B) colour = 0xFF6A5E;
    if (shown == Gamepad::X) colour = 0x6AB0FF;
    if (shown == Gamepad::Y) colour = 0xFFD24A;
    const Text name = nameOf(button);
    const int width = buttonWidth(client, button);
    // round enough, without its corners
    fill(client, x + 2, y, width - 4, HEIGHT, colour, 256);
    fill(client, x + 1, y + 1, 1, HEIGHT - 2, colour, 256);
    fill(client, x + width - 2, y + 1, 1, HEIGHT - 2, colour, 256);
    fill(client, x, y + 2, 1, HEIGHT - 4, colour, 256);
    fill(client, x + width - 1, y + 2, 1, HEIGHT - 4, colour, 256);
    client.fonts.b12Full->renderLeft(client, name, x + (width - textWidth(client, name) + 1) / 2, y + 13, 0x101010, -1);
    return width;
}

Text PadDraw::string(const std::string& s) {
    return Text(s);
}

void PadDraw::changed(Client& client, int x, int y, int width, int height) {
    if (client.gl.enabled) return;
    client.screenAreas.redraw(x, y, width, height);
    client.screenAreas.change(x, y, width, height);
}

} // namespace rt4
