// rt4/Fonts.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Fonts -----------------------------------------------------------------

jvm::Ref<Font> Fonts::p11Full;
jvm::Ref<Font> Fonts::p12Full;
jvm::Ref<Font> Fonts::b12Full;
jvm::Ref<SoftwareFont> Fonts::p11FullSoftware;

Fonts::Fonts() {
}

Fonts::~Fonts() {
}

// client!fn.a (Lclient!ve;Lclient!ve;Z)I
jint Fonts::getReady(jvm::Ref<Js5> fontArchive, jvm::Ref<Js5> metricsArchive) {
    jint ready = 0;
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

// client!ld.a (B)I
jint Fonts::getTotal() {
    return 6;
}

// client!hn.a (Lclient!ve;ILclient!ve;)V
void Fonts::load(jvm::Ref<Js5> fontArchive, jvm::Ref<Js5> metricsArchive) {
    Fonts::p11Full = Font::load(Sprites::p11FullId, metricsArchive, fontArchive);
    if (GlRenderer::enabled) {
        Fonts::p11FullSoftware = SoftwareFont::load(Sprites::p11FullId, fontArchive, metricsArchive);
    } else {
        Fonts::p11FullSoftware = jvm::jcast<SoftwareFont>(Fonts::p11Full);
    }
    Fonts::p12Full = Font::load(Sprites::p12FullId, metricsArchive, fontArchive);
    Fonts::b12Full = Font::load(Sprites::b12FullId, metricsArchive, fontArchive);
}

// client!j.a (BZLclient!na;)V
void Fonts::drawTextOnScreen(jboolean swapBuffers, jvm::Ref<JagString> text) {
    RT4_NOT_PORTED("Fonts.drawTextOnScreen(boolean, JagString)");
    /* Java:
    {
        int maxWidth = p12Full.getMaxLineWidth(text, 250);
        int textHeight = p12Full.getParagraphLineCount(text, 250) * 13;
        if (GlRenderer.enabled) {
            GlRaster.fillRect(6, 6, maxWidth + 4 + 4, textHeight + 8, 0);
            GlRaster.drawRect(6, 6, maxWidth + 4 + 4, textHeight + 4 + 4, 16777215);
        } else {
            SoftwareRaster.fillRect(6, 6, maxWidth + 4 + 4, textHeight + 8, 0);
            SoftwareRaster.drawRect(6, 6, maxWidth + 8, 4 + 4 + textHeight, 16777215);
        }
        p12Full.drawInterfaceText(text, 10, 10, maxWidth, textHeight, 16777215, -1, 1, 1, 0);
        InterfaceList.redrawScreen(6, maxWidth + 8, 6, textHeight + 4 + 4);
        if (!swapBuffers) {
            InterfaceList.forceRedrawScreen(10, 10, textHeight, maxWidth);
        } else if (GlRenderer.enabled) {
            GlRenderer.swapBuffers();
        } else {
            try {
                Graphics graphics = GameShell.canvas.getGraphics();
                SoftwareRaster.frameBuffer.draw(graphics);
            } catch (Exception ex) {
                GameShell.canvas.repaint();
            }
        }
    }
    */
}


} // namespace rt4
