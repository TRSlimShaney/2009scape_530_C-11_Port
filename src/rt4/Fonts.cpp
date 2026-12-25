#include "rt4/Fonts.h"

#include "rt4/Font.h"
#include "rt4/FrameBuffer.h"
#include "rt4/GameShell.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/SoftwareFont.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/Sprites.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<Font> Fonts::p11Full;
jvm::Ref<Font> Fonts::p12Full;
jvm::Ref<Font> Fonts::b12Full;
jvm::Ref<SoftwareFont> Fonts::p11FullSoftware;

Fonts::Fonts() {
}

Fonts::~Fonts() {
}

int Fonts::getReady(jvm::Ref<Js5> fontArchive, jvm::Ref<Js5> metricsArchive) {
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

void Fonts::load(jvm::Ref<Js5> fontArchive, jvm::Ref<Js5> metricsArchive) {
    p11Full = Font::load(Sprites::p11FullId, metricsArchive, fontArchive);
    if (GlRenderer::enabled) {
        p11FullSoftware = SoftwareFont::load(Sprites::p11FullId, fontArchive, metricsArchive);
    } else {
        p11FullSoftware = jvm::jcast<SoftwareFont>(p11Full);
    }
    p12Full = Font::load(Sprites::p12FullId, metricsArchive, fontArchive);
    b12Full = Font::load(Sprites::b12FullId, metricsArchive, fontArchive);
}

void Fonts::drawTextOnScreen(bool swapBuffers, jvm::Ref<JagString> text) {
    int maxWidth = p12Full->getMaxLineWidth(text, 250);
    int textHeight = p12Full->getParagraphLineCount(text, 250) * 13;
    if (GlRenderer::enabled) {
        GlRaster::fillRect(6, 6, maxWidth + 4 + 4, textHeight + 8, 0);
        GlRaster::drawRect(6, 6, maxWidth + 4 + 4, textHeight + 4 + 4, 16777215);
    } else {
        SoftwareRaster::fillRect(6, 6, maxWidth + 4 + 4, textHeight + 8, 0);
        SoftwareRaster::drawRect(6, 6, maxWidth + 8, 4 + 4 + textHeight, 16777215);
    }
    p12Full->drawInterfaceText(text, 10, 10, maxWidth, textHeight, 16777215, -1, 1, 1, 0);
    InterfaceList::redrawScreen(6, maxWidth + 8, 6, textHeight + 4 + 4);
    if (!swapBuffers) {
        InterfaceList::forceRedrawScreen(10, 10, textHeight, maxWidth);
    } else if (GlRenderer::enabled) {
        GlRenderer::swapBuffers();
    } else {
        try {
            jvm::Ref<jext::java_awt_Graphics> graphics = GameShell::canvas->getGraphics();
            SoftwareRaster::frameBuffer->draw(graphics);
        } catch (const jvm::Exception&) {
            GameShell::canvas->repaint();
        }
    }
}

} // namespace rt4
