// See PadDraw.h.
#include "rt4/PadDraw.h"

#include <algorithm>
#include "rt4/Font.h"
#include "rt4/Fonts.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/JagString.h"
#include "rt4/SoftwareRaster.h"

namespace rt4 {

using platform::Gamepad;

constexpr jint PadDraw::HEIGHT;

void PadDraw::fill(jint x, jint y, jint width, jint height, jint colour, jint alpha) {
    if (GlRenderer::enabled) GlRaster::fillRectAlpha(x, y, width, height, colour, alpha);
    else SoftwareRaster::fillRectAlpha(x, y, width, height, colour, alpha);
}

void PadDraw::frame(jint x, jint y, jint width, jint height, jint colour) {
    if (GlRenderer::enabled) GlRaster::drawRect(x, y, width, height, colour);
    else SoftwareRaster::drawRect(x, y, width, height, colour);
}

void PadDraw::line(jint x1, jint y1, jint x2, jint y2, jint colour) {
    if (GlRenderer::enabled) GlRaster::drawLine(x1, y1, x2, y2, colour);
    else SoftwareRaster::drawLine(x1, y1, x2, y2, colour);
}

void PadDraw::text(const jvm::Ref<JagString>& s, jint x, jint y, jint colour) { Fonts::b12Full->renderLeft(s, x, y + 13, colour, 0); }

jint PadDraw::textWidth(const jvm::Ref<JagString>& s) { return Fonts::b12Full->getStringWidth(s); }

namespace {

jvm::Ref<JagString> nameOf(Gamepad::Button button) { return JagString::parse(jvm::String(Gamepad::nameOf(button))); }

} // namespace

jint PadDraw::buttonWidth(Gamepad::Button button) { return std::max<jint>(HEIGHT, textWidth(nameOf(button)) + 8); }

jint PadDraw::button(Gamepad::Button button, jint x, jint y) {
    jint colour = 0xE8E8E8;
    if (button == Gamepad::A) colour = 0x6FD36F;
    if (button == Gamepad::B) colour = 0xFF6A5E;
    if (button == Gamepad::X) colour = 0x6AB0FF;
    if (button == Gamepad::Y) colour = 0xFFD24A;
    const jvm::Ref<JagString> name = nameOf(button);
    const jint width = buttonWidth(button);
    // round enough, without its corners
    fill(x + 2, y, width - 4, HEIGHT, colour, 256);
    fill(x + 1, y + 1, 1, HEIGHT - 2, colour, 256);
    fill(x + width - 2, y + 1, 1, HEIGHT - 2, colour, 256);
    fill(x, y + 2, 1, HEIGHT - 4, colour, 256);
    fill(x + width - 1, y + 2, 1, HEIGHT - 4, colour, 256);
    Fonts::b12Full->renderLeft(name, x + (width - textWidth(name) + 1) / 2, y + 13, 0x101010, -1);
    return width;
}

} // namespace rt4
