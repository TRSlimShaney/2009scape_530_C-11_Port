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

// A PlayStation's buttons with a shape on them, in the order of Gamepad::Button
const int SHAPE = 11;
struct Shape { int color; const char* rows[SHAPE]; };
const Shape SHAPES[] = {
    {0x8CB4FF, {"##.......##", "###.....###", ".###...###.", "..###.###..", "...#####...", "....###....", "...#####...", "..###.###..", ".###...###.", "###.....###", "##.......##"}},
    {0xFF6E64, {"...#####...", ".#########.", ".###...###.", "###.....###", "##.......##", "##.......##", "##.......##", "###.....###", ".###...###.", ".#########.", "...#####..."}},
    {0xF59BD2, {"###########", "###########", "##.......##", "##.......##", "##.......##", "##.......##", "##.......##", "##.......##", "##.......##", "###########", "###########"}},
    {0x5ADCA0, {".....#.....", "....###....", "....###....", "...##.##...", "...##.##...", "..##...##..", "..##...##..", ".##.....##.", ".##.....##.", "###########", "###########"}},
};

const Shape* shapeOf(Gamepad::Button shown) { return Gamepad::isPlayStation() && shown <= Gamepad::Y ? &SHAPES[shown] : nullptr; }

// Round enough, without its corners
void drawKey(Client& client, int x, int y, int width, int color) {
    const int HEIGHT = PadDraw::HEIGHT;
    PadDraw::fill(client, x + 2, y, width - 4, HEIGHT, color, 256);
    PadDraw::fill(client, x + 1, y + 1, 1, HEIGHT - 2, color, 256);
    PadDraw::fill(client, x + width - 2, y + 1, 1, HEIGHT - 2, color, 256);
    PadDraw::fill(client, x, y + 2, 1, HEIGHT - 4, color, 256);
    PadDraw::fill(client, x + width - 1, y + 2, 1, HEIGHT - 4, color, 256);
}

void drawShape(Client& client, const Shape& shape, int x, int y) {
    for (int row = 0; row < SHAPE; row++) {
        for (int column = 0; column < SHAPE; column++) {
            const int start = column;
            while (column < SHAPE && shape.rows[row][column] == '#') column++;
            if (column > start) Raster::fillRect(client, x + start, y + row, column - start, 1, shape.color);
        }
    }
}

} // namespace

int PadDraw::buttonWidth(Client& client, Gamepad::Button button) { return shapeOf(Gamepad::shown(button)) != nullptr ? HEIGHT + 2 : std::max<int>(HEIGHT, textWidth(client, nameOf(button)) + 8); }

int PadDraw::button(Client& client, Gamepad::Button button, int x, int y) {
    int colour = 0xE8E8E8;
    const Gamepad::Button shown = Gamepad::shown(button);
    if (const Shape* const shape = shapeOf(shown)) {
        drawKey(client, x, y, HEIGHT + 2, 0x2A2D32);
        drawShape(client, *shape, x + (HEIGHT + 2 - SHAPE) / 2, y + (HEIGHT - SHAPE) / 2);
        return HEIGHT + 2;
    }
    if (shown == Gamepad::A) colour = 0x6FD36F;
    if (shown == Gamepad::B) colour = 0xFF6A5E;
    if (shown == Gamepad::X) colour = 0x6AB0FF;
    if (shown == Gamepad::Y) colour = 0xFFD24A;
    const Text name = nameOf(button);
    const int width = buttonWidth(client, button);
    drawKey(client, x, y, width, colour);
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
