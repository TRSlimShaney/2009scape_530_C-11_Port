#include "ui/LoadingBar.h"

#include "client/Client.h"
#include "client/GameShell.h"
#include "client/Loading.h"
#include "config/ConsoleProfile.h"
#include "core/LocalizedText.h"
#include "graphics/Font.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "ui/MapLoadingScreen.h"
#include "ui/TitleScreen.h"

namespace rt4 {

void LoadingBar::render(Client& client, bool drawBackground, const Ref<Font>& font) {
    const int WHITE = 0xFFFFFF, RED = 0x8C1111, WIDTH = 300, HEIGHT = 30;
    if (client.gl.enabled || drawBackground) client.titleScreen.drawBackground();
    if (ConsoleProfile::isOn()) return client.mapLoadingScreen.drawStart(false);  // not in the original
    const int middle = client.canvasWidth / 2, left = middle - WIDTH / 2, top = client.canvasHeight / 2 - 16, done = client.loading.percentage * WIDTH / 100;
    font->renderCenter(client, LocalizedText::of(Phrase::GAME0_LOADING), middle, top - 10, WHITE, -1);
    Raster::drawRect(client, left - 2, top - 2, WIDTH + 4, HEIGHT + 4, RED);
    Raster::drawRect(client, left - 1, top - 1, WIDTH + 2, HEIGHT + 2, 0);
    Raster::fillRect(client, left, top, done, HEIGHT, RED);
    Raster::fillRect(client, left + done, top, WIDTH - done, HEIGHT, 0);
    font->renderCenter(client, client.loading.text, middle, top + 20, WHITE, -1);
}

} // namespace rt4
