// rt4/LoadingBar.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/LoadingBar.h"

#include "rt4/Font.h"
#include "rt4/GameShell.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/IndexedSprite.h"
#include "rt4/JagString.h"
#include "rt4/LocalizedText.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/Sprite.h"
#include "rt4/TitleScreen.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- LoadingBar ------------------------------------------------------------

LoadingBar::LoadingBar() {
}

LoadingBar::~LoadingBar() {
}

// client!oj.a (BZLclient!rk;)V
void LoadingBar::render(jboolean drawBackground, jvm::Ref<Font> font) {
    jint y = 0;
    if (GlRenderer::enabled || drawBackground) {
        y = GameShell::canvasHeight;
        jint bgWidth = y * 956 / 503;
        TitleScreen::titleBg->renderResized((GameShell::canvasWidth - bgWidth) / 2, 0, bgWidth, y);
        TitleScreen::logo->renderTransparent(GameShell::canvasWidth / 2 - TitleScreen::logo->width / 2, 18);
    }
    font->renderCenter(LocalizedText::GAME0_LOADING, GameShell::canvasWidth / 2, GameShell::canvasHeight / 2 - 26, 16777215, -1);
    y = GameShell::canvasHeight / 2 - 18;
    if (GlRenderer::enabled) {
        GlRaster::drawRect(GameShell::canvasWidth / 2 - 152, y, 304, 34, 9179409);
        GlRaster::drawRect(GameShell::canvasWidth / 2 - 151, y - -1, 302, 32, 0);
        GlRaster::fillRect(GameShell::canvasWidth / 2 - 150, y + 2, client::mainLoadPercentage * 3, 30, 9179409);
        GlRaster::fillRect(GameShell::canvasWidth / 2 + client::mainLoadPercentage * 3 - 150, y + 2, 300 - client::mainLoadPercentage * 3, 30, 0);
    } else {
        SoftwareRaster::drawRect(GameShell::canvasWidth / 2 - 152, y, 304, 34, 9179409);
        SoftwareRaster::drawRect(GameShell::canvasWidth / 2 - 151, y + 1, 302, 32, 0);
        SoftwareRaster::fillRect(GameShell::canvasWidth / 2 - 150, y + 2, client::mainLoadPercentage * 3, 30, 9179409);
        SoftwareRaster::fillRect(client::mainLoadPercentage * 3 + GameShell::canvasWidth / 2 - 150, y + 2, 300 - client::mainLoadPercentage * 3, 30, 0);
    }
    font->renderCenter(client::mainLoadSecondaryText, GameShell::canvasWidth / 2, GameShell::canvasHeight / 2 + 4, 16777215, -1);
}


} // namespace rt4
