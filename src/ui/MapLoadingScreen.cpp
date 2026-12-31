#include "ui/MapLoadingScreen.h"

#include <algorithm>

#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "core/LocalizedText.h"
#include "core/MonotonicClock.h"
#include "core/OneThread.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/FrameBuffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "graphics/SoftwareRaster.h"
#include "platform/Platform.h"
#include "ui/InterfaceList.h"
#include "ui/ScreenAreas.h"

namespace rt4 {

namespace {

const int WAIT = 400, BETWEEN = 80;  // milliseconds: before the large box comes, and between two pictures of it
const int WIDTH = 380, HEIGHT = 84;
const int LARGE_FONT = 645;  // of the interfaces
const int WHITE = 0xFFFFFF, RED = 0x8C1111, SHADE = 150;

} // namespace

MapLoadingScreen::MapLoadingScreen(Client& client) : client_(client) {}
MapLoadingScreen::~MapLoadingScreen() = default;

bool MapLoadingScreen::isUsed() const { return ConsoleProfile::isOn() && client_.state == Client::LOADING_MAP; }

// Above the player, and not near an edge, where a television may not show it
int MapLoadingScreen::top() const { return client_.canvasHeight * 3 / 10 - HEIGHT / 2; }

void MapLoadingScreen::begin() {
    begun_ = MonotonicClock::currentTimeMillis();
    percent_ = 0;
    isOpen_ = false;
}

void MapLoadingScreen::draw() {
    if (isOpen_) return;  // it is still in the picture
    // Where the large box will cover it
    const Text& text = LocalizedText::of(Phrase::LOADING);
    const Ref<Font>& font = client_.fonts.b12Full;
    const int width = font->getMaxLineWidth(text, WIDTH) + 24, height = 26, left = (client_.canvasWidth - width) / 2, y = top() + (HEIGHT - height) / 2;
    if (!client_.gl.enabled) client_.raster.frameBuffer->makeTarget();
    Raster::resetClip(client_);
    Raster::fillRect(client_, left, y, width, height, 0);
    Raster::drawRect(client_, left, y, width, height, RED);
    font->renderCenter(client_, text, client_.canvasWidth / 2, y + 17, WHITE, -1);
    client_.screenAreas.changeAll();
}

void MapLoadingScreen::progress(double part) {
    if (!isUsed()) return;
    percent_ = std::max(percent_, (int)(std::min(part, 1.0) * 100));
    const int64_t now = MonotonicClock::currentTimeMillis();
    if (now - begun_ < WAIT || (isOpen_ && (percent_ == shown_ || now - shownAt_ < BETWEEN))) return;
    if (!client_.gl.enabled) client_.raster.frameBuffer->makeTarget();
    Raster::resetClip(client_);
    if (!isOpen_) {
        isOpen_ = true;
        font_ = Font::load(client_, LARGE_FONT, client_.interfaces.spriteProvider, client_.interfaces.fontProvider);
        if (font_ == nullptr) font_ = client_.fonts.b12Full;
        Raster::fillRectAlpha(client_, 0, 0, client_.canvasWidth, client_.canvasHeight, 0, SHADE);
    }
    shown_ = percent_;
    shownAt_ = now;
    drawBox();
    if (client_.gl.enabled) {
        client_.gl.swapBuffers();
        client_.gl.copyFrontToBack();
    } else {
        client_.raster.frameBuffer->show();
    }
    if (OneThread::isOn()) platform::catchUp();  // or it would be seen after the loading
}

void MapLoadingScreen::drawBox() {
    const int BORDER = 22, BAR = 16, middle = client_.canvasWidth / 2, left = middle - WIDTH / 2, y = top();
    const int barLeft = left + BORDER, barTop = y + HEIGHT - BORDER - BAR + 4, length = WIDTH - 2 * BORDER, done = length * shown_ / 100;
    Raster::fillRect(client_, left, y, WIDTH, HEIGHT, 0);
    Raster::drawRect(client_, left, y, WIDTH, HEIGHT, RED);
    Raster::drawRect(client_, left + 1, y + 1, WIDTH - 2, HEIGHT - 2, RED);
    font_->renderCenter(client_, LocalizedText::of(Phrase::LOADING), middle, y + 34, WHITE, -1);
    Raster::drawRect(client_, barLeft - 2, barTop - 2, length + 4, BAR + 4, RED);
    Raster::fillRect(client_, barLeft, barTop, done, BAR, RED);
}

void MapLoadingScreen::end() {
    if (!isOpen_) return;
    isOpen_ = false;
    font_ = nullptr;
    client_.screenAreas.redrawAll();
    client_.fullRedraw = true;
}

} // namespace rt4
