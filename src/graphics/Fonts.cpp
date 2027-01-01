#include "graphics/Fonts.h"

#include "client/Client.h"
#include "cache/Js5.h"
#include "core/Text.h"
#include "graphics/Font.h"
#include "graphics/FrameBuffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareRaster.h"
#include "config/ConsoleProfile.h"
#include "ui/NativeLayout.h"
#include "ui/ScreenAreas.h"

namespace rt4 {

namespace {

enum { PLAIN_11, PLAIN_12, BOLD_12, FONTS };

} // namespace

const int Fonts::TOTAL = 2 * FONTS;

struct Fonts::Hidden {
    int ids[FONTS];
};

namespace {

typedef Fonts::Hidden Hidden;

} // namespace

Fonts::Fonts(Client& client) : client_(client), hidden(new Hidden()) {}
Fonts::~Fonts() = default;

void Fonts::init(Js5& sprites) {
    Hidden& my = *hidden;
    my.ids[PLAIN_11] = sprites.getGroupId("p11_full");
    my.ids[PLAIN_12] = sprites.getGroupId("p12_full");
    my.ids[BOLD_12] = sprites.getGroupId("b12_full");
}

int Fonts::getReady(Js5& sprites, Js5& metrics) {
    Hidden& my = *hidden;
    int ready = 0;
    for (const int id : my.ids) ready += sprites.isFileReady(id) + metrics.isFileReady(id);
    return ready;
}

void Fonts::load(Js5& sprites, Js5& metrics) {
    Hidden& my = *hidden;
    p11Full = Font::load(client_, my.ids[PLAIN_11], sprites, metrics);
    p11FullSoftware = client_.gl.enabled ? SoftwareFont::load(my.ids[PLAIN_11], sprites, metrics) : castRef<SoftwareFont>(p11Full);
    p12Full = Font::load(client_, my.ids[PLAIN_12], sprites, metrics);
    b12Full = Font::load(client_, my.ids[BOLD_12], sprites, metrics);
}

void Fonts::drawTextOnScreen(bool isShown, const Text& text) {
    const int WHITE = 0xFFFFFF, BORDER = 4, LEFT = ConsoleProfile::isNative() ? NativeLayout::EDGE + 4 : 10, TOP = LEFT, LINE = 13, MAX_WIDTH = 250;
    const int width = p12Full->getMaxLineWidth(text, MAX_WIDTH), height = p12Full->getParagraphLineCount(text, MAX_WIDTH) * LINE;
    const int boxWidth = width + 2 * BORDER, boxHeight = height + 2 * BORDER;
    Raster::fillRect(client_, LEFT - BORDER, TOP - BORDER, boxWidth, boxHeight, 0);
    Raster::drawRect(client_, LEFT - BORDER, TOP - BORDER, boxWidth, boxHeight, WHITE);
    p12Full->renderParagraph(client_, text, LEFT, TOP, width, height, WHITE, -1, 1, 1, 0);
    client_.screenAreas.redraw(LEFT - BORDER, TOP - BORDER, boxWidth, boxHeight);
    if (!isShown) client_.screenAreas.change(LEFT, TOP, width, height);
    else if (client_.gl.enabled) client_.gl.swapBuffers();
    else client_.raster.frameBuffer->show();
}

} // namespace rt4
