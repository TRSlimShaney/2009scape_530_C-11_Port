#include "ui/TitleScreen.h"

#include "cache/Js5.h"
#include "client/Archives.h"
#include "client/GameLoop.h"
#include "client/GameShell.h"
#include "client/Client.h"
#include "core/Object.h"
#include "gamepad/PadFocus.h"
#include "graphics/Atmosphere.h"
#include "graphics/Flames.h"
#include "graphics/GlRenderer.h"
#include "graphics/IndexedSprite.h"
#include "graphics/Raster.h"
#include "graphics/Sprite.h"
#include "graphics/SpriteFile.h"
#include "net/LoginManager.h"
#include "ui/InterfaceAnimation.h"
#include "ui/InterfaceDrawing.h"
#include "ui/InterfaceLayout.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMenu.h"
#include "ui/MouseCursor.h"
#include "ui/ScreenAreas.h"
#include "world/Camera.h"
#include "world/MapLoader.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

void TitleScreen::open() {
    client_.interfaces.closeAll();
    client_.interfaces.topLevelInterface = client_.login.loginScreenId;
    client_.fitConsolePicture();
    InterfaceLayout::fitAll(client_, false);
    client_.screenAreas.redrawAll();
    client_.interfaces.runOnLoadScripts(client_.interfaces.topLevelInterface);
    start(client_);
}

// In HD a part of the world, which the camera flies over; in SD a picture with flames
void TitleScreen::start(Client& client) {
    client.miniMenu.defaultCursor = -1;
    client.mouseCursor.show(client.mouseCursor.ofScripts);
    client.players.self = makeRef<Player>();
    client.players.self->xFine = client.players.self->yFine = 3000;
    if (!client.gl.enabled) {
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
    client.atmosphere.finishFade();
    client.mapLoader.loadLoginScreen();
    client.setState(Client::LOADING_TITLE_MAP);
}

void TitleScreen::draw() {
    if (client_.interfaces.topLevelInterface != -1) InterfaceAnimation::update(client_, client_.interfaces.topLevelInterface);
    client_.interfaceDrawing.draw();
    Raster::resetClip(client_);
    client_.padFocus.draw();  // not in the original
    client_.gameLoop.undrawnCycles = 0;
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
