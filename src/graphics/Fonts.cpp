#include "graphics/Fonts.h"

#include "cache/Js5.h"
#include "core/Text.h"
#include "graphics/Font.h"
#include "graphics/FrameBuffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareRaster.h"
#include "ui/ScreenAreas.h"

namespace rt4 {

Ref<Font> Fonts::p11Full;
Ref<Font> Fonts::p12Full;
Ref<Font> Fonts::b12Full;
Ref<SoftwareFont> Fonts::p11FullSoftware;

namespace {

enum { PLAIN_11, PLAIN_12, BOLD_12, FONTS };
int s_ids[FONTS];

} // namespace

const int Fonts::TOTAL = 2 * FONTS;

void Fonts::init(const Ref<Js5>& sprites) {
    s_ids[PLAIN_11] = sprites->getGroupId("p11_full");
    s_ids[PLAIN_12] = sprites->getGroupId("p12_full");
    s_ids[BOLD_12] = sprites->getGroupId("b12_full");
}

int Fonts::getReady(const Ref<Js5>& sprites, const Ref<Js5>& metrics) {
    int ready = 0;
    for (const int id : s_ids) ready += sprites->isFileReady(id) + metrics->isFileReady(id);
    return ready;
}

void Fonts::load(const Ref<Js5>& sprites, const Ref<Js5>& metrics) {
    p11Full = Font::load(s_ids[PLAIN_11], sprites, metrics);
    p11FullSoftware = GlRenderer::enabled ? SoftwareFont::load(s_ids[PLAIN_11], sprites, metrics) : castRef<SoftwareFont>(p11Full);
    p12Full = Font::load(s_ids[PLAIN_12], sprites, metrics);
    b12Full = Font::load(s_ids[BOLD_12], sprites, metrics);
}

void Fonts::drawTextOnScreen(bool isShown, const Text& text) {
    const int WHITE = 0xFFFFFF, BORDER = 4, LEFT = 10, TOP = 10, LINE = 13, MAX_WIDTH = 250;
    const int width = p12Full->getMaxLineWidth(text, MAX_WIDTH), height = p12Full->getParagraphLineCount(text, MAX_WIDTH) * LINE;
    const int boxWidth = width + 2 * BORDER, boxHeight = height + 2 * BORDER;
    Raster::fillRect(LEFT - BORDER, TOP - BORDER, boxWidth, boxHeight, 0);
    Raster::drawRect(LEFT - BORDER, TOP - BORDER, boxWidth, boxHeight, WHITE);
    p12Full->renderParagraph(text, LEFT, TOP, width, height, WHITE, -1, 1, 1, 0);
    ScreenAreas::redraw(LEFT - BORDER, TOP - BORDER, boxWidth, boxHeight);
    if (!isShown) ScreenAreas::change(LEFT, TOP, width, height);
    else if (GlRenderer::enabled) GlRenderer::swapBuffers();
    else SoftwareRaster::frameBuffer->show();
}

} // namespace rt4
