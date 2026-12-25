// See PadDraw.h.
#include "rt4/PadDraw.h"

#include <algorithm>
#include "rt4/Font.h"
#include "rt4/Fonts.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/SoftwareRaster.h"

namespace rt4 {

using platform::Gamepad;

constexpr int PadDraw::HEIGHT;

void PadDraw::fill(int x, int y, int width, int height, int colour, int alpha) {
    if (GlRenderer::enabled) GlRaster::fillRectAlpha(x, y, width, height, colour, alpha);
    else SoftwareRaster::fillRectAlpha(x, y, width, height, colour, alpha);
}

void PadDraw::frame(int x, int y, int width, int height, int colour) {
    if (GlRenderer::enabled) GlRaster::drawRect(x, y, width, height, colour);
    else SoftwareRaster::drawRect(x, y, width, height, colour);
}

void PadDraw::line(int x1, int y1, int x2, int y2, int colour) {
    if (GlRenderer::enabled) GlRaster::drawLine(x1, y1, x2, y2, colour);
    else SoftwareRaster::drawLine(x1, y1, x2, y2, colour);
}

void PadDraw::text(const jvm::Ref<JagString>& s, int x, int y, int colour, bool shadow) {
    Fonts::b12Full->renderLeft(s, x, y + 13, colour, shadow ? 0 : -1);
}

int PadDraw::textWidth(const jvm::Ref<JagString>& s) { return Fonts::b12Full->getStringWidth(s); }

namespace {

jvm::Ref<JagString> nameOf(Gamepad::Button button) { return JagString::parse(jvm::String(Gamepad::nameOf(button))); }

} // namespace

int PadDraw::buttonWidth(Gamepad::Button button) { return std::max<int>(HEIGHT, textWidth(nameOf(button)) + 8); }

int PadDraw::button(Gamepad::Button button, int x, int y) {
    int colour = 0xE8E8E8;
    const Gamepad::Button shown = Gamepad::shown(button);
    if (shown == Gamepad::A) colour = 0x6FD36F;
    if (shown == Gamepad::B) colour = 0xFF6A5E;
    if (shown == Gamepad::X) colour = 0x6AB0FF;
    if (shown == Gamepad::Y) colour = 0xFFD24A;
    const jvm::Ref<JagString> name = nameOf(button);
    const int width = buttonWidth(button);
    // round enough, without its corners
    fill(x + 2, y, width - 4, HEIGHT, colour, 256);
    fill(x + 1, y + 1, 1, HEIGHT - 2, colour, 256);
    fill(x + width - 2, y + 1, 1, HEIGHT - 2, colour, 256);
    fill(x, y + 2, 1, HEIGHT - 4, colour, 256);
    fill(x + width - 1, y + 2, 1, HEIGHT - 4, colour, 256);
    Fonts::b12Full->renderLeft(name, x + (width - textWidth(name) + 1) / 2, y + 13, 0x101010, -1);
    return width;
}

jvm::Ref<JagString> PadDraw::string(const std::string& s) {
    std::string coded;
    for (char c : s) {
        const int b = (unsigned char)c;
        if (b >= 40 && b <= 45) {
            coded += (char)(40 + b / 43);
            coded += (char)(48 + b % 43);
        } else {
            coded += c;
        }
    }
    return JagString::parse(coded);
}

void PadDraw::changed(int x, int y, int width, int height) {
    if (GlRenderer::enabled) return;
    InterfaceList::redrawScreen(x, width, y, height);
    InterfaceList::forceRedrawScreen(x, y, height, width);
}

} // namespace rt4
