// rt4/LoadingBarAwt.java -> C++11. Hand-ported.
#include "rt4/LoadingBarAwt.h"

#include "rt4/GameShell.h"
#include "rt4/JagString.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- LoadingBarAwt ---------------------------------------------------------

jvm::Ref<jext::java_awt_FontMetrics> LoadingBarAwt::fontMetrics;
jvm::Ref<jext::java_awt_Image> LoadingBarAwt::loadingBar;
jvm::Ref<jext::java_awt_Font> LoadingBarAwt::font;

LoadingBarAwt::LoadingBarAwt() {
}

LoadingBarAwt::~LoadingBarAwt() {
}

// client!bc.a (Ljava/awt/Color;ZZLclient!na;I)V
void LoadingBarAwt::render(jvm::Ref<jext::java_awt_Color> color, jboolean redraw, jvm::Ref<JagString> text, jint progress) {
    try {
        Ref<jext::java_awt_Graphics> g = GameShell::canvas->getGraphics();
        if (font == nullptr) {
            font = jnew<jext::java_awt_Font>("Helvetica", 1, 13);
            fontMetrics = GameShell::canvas->getFontMetrics(font);
        }
        if (redraw) {
            g->setColor(jext::java_awt_Color::black());
            g->fillRect(0, 0, GameShell::canvasWidth, GameShell::canvasHeight);
        }
        if (color == nullptr) {
            color = jnew<jext::java_awt_Color>(140, 17, 17);
        }
        // Java draws the bar into a 304x34 offscreen image (canvas.createImage) and blits it; when
        // that fails it draws the same thing straight to the canvas, which is what the port does.
        jint x = GameShell::canvasWidth / 2 - 152;
        jint y = GameShell::canvasHeight / 2 - 18;
        g->setColor(color);
        g->drawRect(x, y, 303, 33);
        g->fillRect(x + 2, y + 2, progress * 3, 30);
        g->setColor(jext::java_awt_Color::black());
        g->drawRect(x + 1, y + 1, 301, 31);
        g->fillRect(progress * 3 + x + 2, y + 2, 300 - progress * 3, 30);
        g->setFont(font);
        g->setColor(jext::java_awt_Color::white());
        text->drawString(y + 22, x + (-text->stringWidth(fontMetrics) + 304) / 2, g);
        if (client::mainLoadPrimaryText != nullptr) {
            g->setFont(font);
            g->setColor(jext::java_awt_Color::white());
            client::mainLoadPrimaryText->drawString(GameShell::canvasHeight / 2 - 26, GameShell::canvasWidth / 2 - client::mainLoadPrimaryText->stringWidth(fontMetrics) / 2, g);
        }
    } catch (const jvm::Exception& ignored) {
        GameShell::canvas->repaint();
    }
}

// client!n.a (B)V
void LoadingBarAwt::clear() {
    LoadingBarAwt::fontMetrics = nullptr;
    LoadingBarAwt::font = nullptr;
    LoadingBarAwt::loadingBar = nullptr;
}


} // namespace rt4
