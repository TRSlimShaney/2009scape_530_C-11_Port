// rt4/LoadingBarAwt.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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
    RT4_NOT_PORTED("LoadingBarAwt.render(Color, boolean, JagString, int)");
    /* Java:
    {
        try {
            Graphics g = GameShell.canvas.getGraphics();
            if (font == null) {
                font = new Font("Helvetica", 1, 13);
                fontMetrics = GameShell.canvas.getFontMetrics(font);
            }
            if (redraw) {
                g.setColor(Color.black);
                g.fillRect(0, 0, GameShell.canvasWidth, GameShell.canvasHeight);
            }
            if (color == null) {
                color = new Color(140, 17, 17);
            }
            try {
                if (loadingBar == null) {
                    loadingBar = GameShell.canvas.createImage(304, 34);
                }
                Graphics loadingBarGraphics = loadingBar.getGraphics();
                loadingBarGraphics.setColor(color);
                loadingBarGraphics.drawRect(0, 0, 303, 33);
                loadingBarGraphics.fillRect(2, 2, progress * 3, 30);
                loadingBarGraphics.setColor(Color.black);
                loadingBarGraphics.drawRect(1, 1, 301, 31);
                loadingBarGraphics.fillRect(progress * 3 + 2, 2, 300 - progress * 3, 30);
                loadingBarGraphics.setFont(font);
                loadingBarGraphics.setColor(Color.white);
                text.drawString(22, (304 - text.stringWidth(fontMetrics)) / 2, loadingBarGraphics);
                g.drawImage(loadingBar, GameShell.canvasWidth / 2 - 152, GameShell.canvasHeight / 2 + -18, null);
            } catch (Exception ignored) {
                int x = GameShell.canvasWidth / 2 - 152;
                int y = GameShell.canvasHeight / 2 - 18;
                g.setColor(color);
                g.drawRect(x, y, 303, 33);
                g.fillRect(x + 2, y + 2, progress * 3, 30);
                g.setColor(Color.black);
                g.drawRect(x + 1, y - -1, 301, 31);
                g.fillRect(progress * 3 + x + 2, y + 2, 300 - progress * 3, 30);
                g.setFont(font);
                g.setColor(Color.white);
                text.drawString(y + 22, x + (-text.stringWidth(fontMetrics) + 304) / 2, g);
            }
            if (client.mainLoadPrimaryText != null) {
                g.setFont(font);
                g.setColor(Color.white);
                client.mainLoadPrimaryText.drawString(GameShell.canvasHeight / 2 - 26, GameShell.canvasWidth / 2 - client.mainLoadPrimaryText.stringWidth(fontMetrics) / 2, g);
            }
        } catch (Exception ignored) {
            GameShell.canvas.repaint();
        }
    }
    */
}

// client!n.a (B)V
void LoadingBarAwt::clear() {
    LoadingBarAwt::fontMetrics = nullptr;
    LoadingBarAwt::font = nullptr;
    LoadingBarAwt::loadingBar = nullptr;
}


} // namespace rt4
