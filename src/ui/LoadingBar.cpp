#include "ui/LoadingBar.h"

#include "client/client.h"
#include "client/GameShell.h"
#include "core/Text.h"
#include "core/LocalizedText.h"
#include "graphics/Font.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "graphics/IndexedSprite.h"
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
    Raster::drawRect(GameShell::canvasWidth / 2 - 152, y, 304, 34, 9179409);
    Raster::drawRect(GameShell::canvasWidth / 2 - 151, y + 1, 302, 32, 0);
    Raster::fillRect(GameShell::canvasWidth / 2 - 150, y + 2, client::mainLoadPercentage * 3, 30, 9179409);
    Raster::fillRect(client::mainLoadPercentage * 3 + GameShell::canvasWidth / 2 - 150, y + 2, 300 - client::mainLoadPercentage * 3, 30, 0);
    font->renderCenter(client::mainLoadSecondaryText, GameShell::canvasWidth / 2, GameShell::canvasHeight / 2 + 4, 16777215, -1);
}

} // namespace rt4
