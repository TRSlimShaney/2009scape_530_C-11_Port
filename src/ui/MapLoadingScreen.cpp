#include "ui/MapLoadingScreen.h"

#include <algorithm>

#include "cache/Js5.h"
#include "client/Archives.h"
#include "client/Client.h"
#include "client/Loading.h"
#include "config/ConsoleProfile.h"
#include "core/LocalizedText.h"
#include "core/MonotonicClock.h"
#include "core/OneThread.h"
#include "gamepad/PadDraw.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/FrameBuffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/SpriteFile.h"
#include "platform/Platform.h"
#include "ui/Chat.h"
#include "ui/InterfaceList.h"
#include "ui/ScreenAreas.h"

namespace rt4 {

namespace {

const int WAIT = 400, BETWEEN = 80;  // milliseconds: before the large box comes, and between two pictures of it
const int WIDTH = 380, HEIGHT = 84;
const int LOGOUT = 182, PATIENCE = 6000;  // the interface with the button, and milliseconds
const int LARGE_FONT = 645;  // of the interfaces
const int WHITE = 0xFFFFFF, RED = 0x8C1111, SHADE = 150;

} // namespace

MapLoadingScreen::MapLoadingScreen(Client& client) : client_(client) {}
MapLoadingScreen::~MapLoadingScreen() = default;

bool MapLoadingScreen::isUsed() const { return ConsoleProfile::isOn() && (client_.state == Client::LOADING_MAP || client_.state == Client::LOADING_TITLE_MAP); }

// Above the player, and not near an edge, where a television may not show it
int MapLoadingScreen::top() const { return client_.canvasHeight * 3 / 10 - HEIGHT / 2; }

void MapLoadingScreen::begin() {
    leftAt_ = 0;
    begun_ = MonotonicClock::currentTimeMillis();
    percent_ = 0;
    isOpen_ = false;
}

void MapLoadingScreen::draw() {
    if (isOpen_ || client_.state == Client::LOADING_TITLE_MAP) return;  // it is still in the picture; or HD's title screen comes in a moment
    if (!client_.gl.enabled) client_.raster.frameBuffer->makeTarget();
    Raster::resetClip(client_);
    drawSmall(LocalizedText::of(Phrase::LOADING));
    client_.screenAreas.changeAll();
}

// Where the large box will cover it
void MapLoadingScreen::drawSmall(const Text& text) {
    const Ref<Font>& font = client_.fonts.b12Full;
    const int width = font->getMaxLineWidth(text, WIDTH) + 24, height = 26, left = (client_.canvasWidth - width) / 2, y = top() + (HEIGHT - height) / 2;
    Raster::fillRect(client_, left, y, width, height, 0);
    Raster::drawRect(client_, left, y, width, height, RED);
    font->renderCenter(client_, text, client_.canvasWidth / 2, y + 17, WHITE, -1);
    PadDraw::changed(client_, left, y, width, height);
}

void MapLoadingScreen::clicked(int component) {
    if (!ConsoleProfile::isOn() || component >> 16 != LOGOUT) return;
    leftAt_ = MonotonicClock::currentTimeMillis();
    messagesThen_ = client_.chat.size;
}

void MapLoadingScreen::drawLeaving() {
    if (leftAt_ == 0) return;
    bool isRefused = MonotonicClock::currentTimeMillis() - leftAt_ > PATIENCE;
    for (int i = 0; i < std::min(client_.chat.size - messagesThen_, +Chat::MAX_SIZE); i++) isRefused = isRefused || client_.chat.types[i] == 0;
    if (isRefused) leftAt_ = 0;
    else drawSmall("Logging out - please wait.");
}

void MapLoadingScreen::progress(double part) {
    if (!isUsed() || client_.state == Client::LOADING_TITLE_MAP) return;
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
    drawBox(top(), shown_);
    if (client_.gl.enabled) {
        client_.gl.swapBuffers();
        client_.gl.copyFrontToBack();
    } else {
        client_.raster.frameBuffer->show();
    }
    if (OneThread::isOn()) platform::catchUp();  // or it would be seen after the loading
}

void MapLoadingScreen::drawBox(int y, int percent) {
    const int BORDER = 22, BAR = 16, middle = client_.canvasWidth / 2, left = middle - WIDTH / 2;
    const int barLeft = left + BORDER, barTop = y + HEIGHT - BORDER - BAR + 4, length = WIDTH - 2 * BORDER, done = length * std::max(0, std::min(percent, 100)) / 100;
    Raster::fillRect(client_, left, y, WIDTH, HEIGHT, 0);
    Raster::drawRect(client_, left, y, WIDTH, HEIGHT, RED);
    Raster::drawRect(client_, left + 1, y + 1, WIDTH - 2, HEIGHT - 2, RED);
    if (font_ != nullptr) font_->renderCenter(client_, LocalizedText::of(Phrase::LOADING), middle, y + 34, WHITE, -1);
    Raster::drawRect(client_, barLeft - 2, barTop - 2, length + 4, BAR + 4, RED);
    Raster::fillRect(client_, barLeft, barTop, done, BAR, RED);
}

void MapLoadingScreen::drawStart(bool isEverything) {
    if (client_.raster.frameBuffer == nullptr && !client_.gl.enabled) return;
    const bool isFirst = client_.state == Client::STARTING;
    if (font_ == nullptr || isFontOfGl_ != client_.gl.enabled) {
        font_ = nullptr;
        isFontOfGl_ = client_.gl.enabled;
        const Borrowed<Js5>&sprites = client_.archives.all[Archives::SPRITES], &metrics = client_.archives.all[Archives::FONTS];
        if (isFirst && !wasLookedFor_) {  // the archives only open when the server has answered, which can take ten seconds
            wasLookedFor_ = true;
            const Array<int8_t> data = client_.archives.readEarly(Archives::FONTS, LARGE_FONT);
            const SpriteFile glyphs(client_.archives.readEarly(Archives::SPRITES, LARGE_FONT));
            if (data != nullptr && glyphs.isLoaded()) font_ = makeRef<SoftwareFont>(data, glyphs);
        } else if (!isFirst && sprites->isFileReady(LARGE_FONT) && metrics->isFileReady(LARGE_FONT)) {
            font_ = Font::load(client_, LARGE_FONT, sprites, metrics);
        }
    }
    if (!client_.gl.enabled) client_.raster.frameBuffer->makeTarget();
    Raster::resetClip(client_);
    if (isFirst && isEverything) Raster::clear(client_);
    drawBox((client_.canvasHeight - HEIGHT) / 2, client_.loading.percentage);
    if (isFirst) client_.raster.frameBuffer->show();
}

void MapLoadingScreen::endStart() { font_ = nullptr; }

void MapLoadingScreen::end() {
    if (!isOpen_) return;
    isOpen_ = false;
    font_ = nullptr;
    client_.screenAreas.redrawAll();
    client_.fullRedraw = true;
}

} // namespace rt4
