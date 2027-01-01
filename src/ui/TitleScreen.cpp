#include "ui/TitleScreen.h"

#include "cache/Js5.h"
#include "client/Archives.h"
#include "client/GameLoop.h"
#include "client/GameShell.h"
#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "core/Object.h"
#include "gamepad/PadFocus.h"
#include "graphics/Atmosphere.h"
#include "graphics/Flames.h"
#include "graphics/Font.h"
#include "graphics/GlRenderer.h"
#include "graphics/IndexedSprite.h"
#include "graphics/Raster.h"
#include "graphics/Sprite.h"
#include "graphics/SpriteFile.h"
#include "net/LoginManager.h"
#include "ui/Component.h"
#include "ui/InterfaceAnimation.h"
#include "ui/InterfaceDrawing.h"
#include "ui/InterfaceLayout.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMenu.h"
#include "ui/MouseCursor.h"
#include "ui/NativeLayout.h"
#include "ui/ScreenAreas.h"
#include "world/Camera.h"
#include "world/MapLoader.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

void TitleScreen::open() {
    client_.interfaces.closeAll();
    ConsoleProfile::openLogin();
    isWaiting_ = ConsoleProfile::isOn() && !wasOpened_;
    NativeLayout::hasLargeLogo = isWaiting_;
    wasOpened_ = true;
    framesLeft_ = 100;  // or one that isn't there would be waited for without end
    client_.interfaces.topLevelInterface = client_.login.loginScreenId;
    client_.fitConsolePicture();
    InterfaceLayout::fitAll(client_, false);
    client_.screenAreas.redrawAll();
    client_.interfaces.runOnLoadScripts(client_.interfaces.topLevelInterface);
    start(client_);
}

bool TitleScreen::hasScene(Client& client) { return client.gl.enabled || ConsoleProfile::hasLoginScene(); }

// In HD a part of the world, which the camera flies over; in SD a picture with flames
void TitleScreen::start(Client& client) {
    client.miniMenu.defaultCursor = -1;
    client.mouseCursor.show(client.mouseCursor.ofScripts);
    client.players.self = makeRef<Player>();
    client.players.self->xFine = client.players.self->yFine = 3000;
    if (!hasScene(client)) {
        client.flames.load(client.archives.all[Archives::SPRITES]);
        client.setState(Client::TITLE);
        return;
    }
    if (client.camera.mode == Camera::LOCKED) {
        client.camera.view.x = client.camera.place.x << 7;
        client.camera.view.y = client.camera.place.y << 7;
    } else {
        client.camera.updateForLogin();
    }
    if (client.gl.enabled) client.atmosphere.finishFade();
    client.mapLoader.loadLoginScreen();
    client.setState(Client::LOADING_TITLE_MAP);
}

void TitleScreen::draw() {
    if (client_.interfaces.topLevelInterface != -1) InterfaceAnimation::update(client_, client_.interfaces.topLevelInterface);
    if (isWaiting_ && framesLeft_ > 0) {  // not in the original: the loading screen stays until the pictures are read
        framesLeft_--;
        if (!hasPictures()) return;
        framesLeft_ = 0;
    }
    client_.interfaceDrawing.draw();
    Raster::resetClip(client_);
    if (isWaiting_) askForStart();
    else client_.padFocus.draw();  // not in the original
    client_.gameLoop.undrawnCycles = 0;
}

void TitleScreen::begin() {
    isWaiting_ = NativeLayout::hasLargeLogo = false;
    largeFont_ = nullptr;
    InterfaceLayout::fitAll(client_, true);
}

bool TitleScreen::isInFirstLayer(const Component& c) const { return c.layer == client_.login.loginScreenId << 16 && c.childId == -1; }

bool TitleScreen::hasWideForm() const {
    const int login = client_.login.loginScreenId;
    if (login == -1 || client_.interfaces.topLevelInterface != login) return false;
    const auto& all = client_.interfaces.components.at(login);
    if (all == nullptr) return false;  // it is only about to open
    for (const Ref<Component>& c : all) {
        if (c != nullptr && c->type == Component::LAYER && isInFirstLayer(*c) && !c->hidden && c->baseWidth > ConsoleProfile::SD_OUTPUT_WIDTH) return true;
    }
    return false;
}

// On the television's own pixels a wide form would cover only a part of the logo
bool TitleScreen::hides(const Component& c) const {
    if (!isInFirstLayer(c)) return false;
    if (isWaiting_) return c.type == Component::LAYER;
    return c.type == Component::SPRITE && ConsoleProfile::hasLoginScene() && hasWideForm();
}

// The only picture there that isn't as large as the screen
int TitleScreen::logoDown(const Component& c) const {
    if (!isWaiting_ || ConsoleProfile::isNative() || c.type != Component::SPRITE || !isInFirstLayer(c) || c.width >= client_.canvasWidth) return 0;
    return client_.canvasHeight * 2 / 5 - c.height / 2 - c.y;
}

bool TitleScreen::hasPictures() const {
    for (const Ref<Component>& c : client_.interfaces.components.at(client_.login.loginScreenId)) {
        if (c != nullptr && c->type == Component::SPRITE && isInFirstLayer(*c) && !c->hidden && c->getSprite(client_, false) == nullptr) return false;
    }
    return true;
}

void TitleScreen::askForStart() {
    const int SECOND = 50, SHOWN = 32, LARGE_FONT = 645;  // in cycles
    if (largeFont_ == nullptr) largeFont_ = Font::load(client_, LARGE_FONT, client_.interfaces.spriteProvider, client_.interfaces.fontProvider);
    if (largeFont_ != nullptr && client_.cycle % SECOND < SHOWN) largeFont_->renderCenter(client_, "Press Start Button", client_.canvasWidth / 2, client_.canvasHeight * 7 / 10, 0xFFFFFF, 0);
}

struct TitleScreen::Hidden {
    int backgroundId = -1, logoId = -1;
    Ref<Sprite> background;
    Ref<IndexedSprite> logo;
};

namespace {

typedef TitleScreen::Hidden Hidden;

} // namespace

TitleScreen::TitleScreen(Client& client) : client_(client), hidden(new Hidden()) {}
TitleScreen::~TitleScreen() = default;

void TitleScreen::drawBackground() {
    Hidden& my = *hidden;
    const int height = client_.canvasHeight, width = height * 956 / 503;
    my.background->renderResized(client_, (client_.canvasWidth - width) / 2, 0, width, height);
    my.logo->renderTransparent(client_, client_.canvasWidth / 2 - my.logo->width / 2, 18);
}

void TitleScreen::load(Js5& archive) {
    Hidden& my = *hidden;
    if (my.background != nullptr) return;
    Raster::clear(client_);
    const Ref<Sprite> background = SpriteFile::byId(archive, my.backgroundId).sprite(client_);
    my.logo = SpriteFile::byId(archive, my.logoId).indexedSprite(client_);
    need(background);
    need(my.logo);
    my.background = background;
    drawBackground();
}

void TitleScreen::clear() {
    Hidden& my = *hidden;
    my.background = nullptr;
    my.logo = nullptr;
}

void TitleScreen::init(Js5& archive) {
    Hidden& my = *hidden;
    my.backgroundId = archive.getGroupId("titlebg");
    my.logoId = archive.getGroupId("logo");
}

int TitleScreen::getReady(Js5& archive) { Hidden& my = *hidden; return archive.isFileReady(my.backgroundId) + archive.isFileReady(my.logoId); }

} // namespace rt4
