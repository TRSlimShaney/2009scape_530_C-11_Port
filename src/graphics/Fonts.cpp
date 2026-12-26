#include "graphics/Fonts.h"

#include "cache/Js5.h"
#include "client/GameShell.h"
#include "core/Text.h"
#include "graphics/Font.h"
#include "graphics/FrameBuffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/Sprites.h"
#include "ui/InterfaceList.h"
#include "ui/ScreenAreas.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<Font> Fonts::p11Full;
Ref<Font> Fonts::p12Full;
Ref<Font> Fonts::b12Full;
Ref<SoftwareFont> Fonts::p11FullSoftware;

int Fonts::getReady(Ref<Js5> fontArchive, Ref<Js5> metricsArchive) {
    int ready = 0;
    if (fontArchive->isFileReady(Sprites::p11FullId)) {
        ready++;
    }
    if (fontArchive->isFileReady(Sprites::p12FullId)) {
        ready++;
    }
    if (fontArchive->isFileReady(Sprites::b12FullId)) {
        ready++;
    }
    if (metricsArchive->isFileReady(Sprites::p11FullId)) {
        ready++;
    }
    if (metricsArchive->isFileReady(Sprites::p12FullId)) {
        ready++;
    }
    if (metricsArchive->isFileReady(Sprites::b12FullId)) {
        ready++;
    }
    return ready;
}

int Fonts::getTotal() {
    return 6;
}

void Fonts::load(Ref<Js5> fontArchive, Ref<Js5> metricsArchive) {
    p11Full = Font::load(Sprites::p11FullId, metricsArchive, fontArchive);
    if (GlRenderer::enabled) {
        p11FullSoftware = SoftwareFont::load(Sprites::p11FullId, metricsArchive, fontArchive);
    } else {
        p11FullSoftware = castRef<SoftwareFont>(p11Full);
    }
    p12Full = Font::load(Sprites::p12FullId, metricsArchive, fontArchive);
    b12Full = Font::load(Sprites::b12FullId, metricsArchive, fontArchive);
}

void Fonts::drawTextOnScreen(bool swapBuffers, Text text) {
    int maxWidth = p12Full->getMaxLineWidth(text, 250);
    int textHeight = p12Full->getParagraphLineCount(text, 250) * 13;
    Raster::fillRect(6, 6, maxWidth + 4 + 4, textHeight + 8, 0);
    Raster::drawRect(6, 6, maxWidth + 8, 4 + 4 + textHeight, 16777215);
    p12Full->renderParagraph(text, 10, 10, maxWidth, textHeight, 16777215, -1, 1, 1, 0);
    ScreenAreas::redraw(6, 6, maxWidth + 8, textHeight + 4 + 4);
    if (!swapBuffers) {
        ScreenAreas::change(10, 10, maxWidth, textHeight);
    } else if (GlRenderer::enabled) {
        GlRenderer::swapBuffers();
    } else {
        try {
            Ref<jext::java_awt_Graphics> graphics = GameShell::canvas->getGraphics();
            SoftwareRaster::frameBuffer->draw(graphics);
        } catch (const jvm::Exception&) {
            GameShell::canvas->repaint();
        }
    }
}

} // namespace rt4
