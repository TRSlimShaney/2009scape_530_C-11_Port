#include "ui/LoadingBarAwt.h"

#include "client/client.h"
#include "client/GameShell.h"
#include "core/Text.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<jext::java_awt_FontMetrics> LoadingBarAwt::fontMetrics;
Ref<jext::java_awt_Image> LoadingBarAwt::loadingBar;
Ref<jext::java_awt_Font> LoadingBarAwt::font;

void LoadingBarAwt::render(Ref<jext::java_awt_Color> color, bool redraw, Text text, int progress) {
    try {
        Ref<jext::java_awt_Graphics> g = GameShell::canvas->getGraphics();
        if (font == nullptr) {
            font = makeRef<jext::java_awt_Font>("Helvetica", 1, 13);
            fontMetrics = GameShell::canvas->getFontMetrics(font);
        }
        if (redraw) {
            g->setColor(jext::java_awt_Color::black());
            g->fillRect(0, 0, GameShell::canvasWidth, GameShell::canvasHeight);
        }
        if (color == nullptr) {
            color = makeRef<jext::java_awt_Color>(140, 17, 17);
        }
        // Java draws the bar into a 304x34 offscreen image (canvas.createImage) and blits it; when
        // that fails it draws the same thing straight to the canvas, which is what the port does.
        int x = GameShell::canvasWidth / 2 - 152;
        int y = GameShell::canvasHeight / 2 - 18;
        g->setColor(color);
        g->drawRect(x, y, 303, 33);
        g->fillRect(x + 2, y + 2, progress * 3, 30);
        g->setColor(jext::java_awt_Color::black());
        g->drawRect(x + 1, y + 1, 301, 31);
        g->fillRect(progress * 3 + x + 2, y + 2, 300 - progress * 3, 30);
        g->setFont(font);
        g->setColor(jext::java_awt_Color::white());
        g->drawString(text.toUtf8(), x + (304 - fontMetrics->stringWidth(text.toUtf8())) / 2, y + 22);
        if (client::mainLoadPrimaryText != nullptr) {
            g->setFont(font);
            g->setColor(jext::java_awt_Color::white());
            const jvm::String primary = client::mainLoadPrimaryText.toUtf8();
            g->drawString(primary, GameShell::canvasWidth / 2 - fontMetrics->stringWidth(primary) / 2, GameShell::canvasHeight / 2 - 26);
        }
    } catch (const jvm::Exception& ignored) {
        GameShell::canvas->repaint();
    }
}

void LoadingBarAwt::clear() {
    fontMetrics = nullptr;
    font = nullptr;
    loadingBar = nullptr;
}

} // namespace rt4
