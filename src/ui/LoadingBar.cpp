#include "ui/LoadingBar.h"

#include "client/Client.h"
#include "client/GameShell.h"
#include "client/Loading.h"
#include "core/LocalizedText.h"
#include "graphics/Font.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "ui/TitleScreen.h"

namespace rt4 {

void LoadingBar::render(bool drawBackground, const Ref<Font>& font) {
    const int WHITE = 0xFFFFFF, RED = 0x8C1111, WIDTH = 300, HEIGHT = 30;
    if (theClient().gl.enabled || drawBackground) theClient().titleScreen.drawBackground();
    const int middle = theClient().canvasWidth / 2, left = middle - WIDTH / 2, top = theClient().canvasHeight / 2 - 16, done = theClient().loading.percentage * WIDTH / 100;
    font->renderCenter(LocalizedText::of(Phrase::GAME0_LOADING), middle, top - 10, WHITE, -1);
    Raster::drawRect(left - 2, top - 2, WIDTH + 4, HEIGHT + 4, RED);
    Raster::drawRect(left - 1, top - 1, WIDTH + 2, HEIGHT + 2, 0);
    Raster::fillRect(left, top, done, HEIGHT, RED);
    Raster::fillRect(left + done, top, WIDTH - done, HEIGHT, 0);
    font->renderCenter(theClient().loading.text, middle, top + 20, WHITE, -1);
}

} // namespace rt4
