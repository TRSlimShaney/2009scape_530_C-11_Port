#include "ui/LoadingBar.h"

#include "client/client.h"
#include "client/GameShell.h"
#include "core/JagString.h"
#include "core/LocalizedText.h"
#include "graphics/Font.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/Sprite.h"
#include "ui/TitleScreen.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

void LoadingBar::render(bool drawBackground, Ref<Font> font) {
    int y = 0;
    if (GlRenderer::enabled || drawBackground) {
        y = GameShell::canvasHeight;
        int bgWidth = y * 956 / 503;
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
