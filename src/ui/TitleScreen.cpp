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
    theClient().interfaces.closeAll();
    theClient().interfaces.topLevelInterface = theClient().login.loginScreenId;
    InterfaceLayout::fitAll(false);
    theClient().screenAreas.redrawAll();
    theClient().interfaces.runOnLoadScripts(theClient().interfaces.topLevelInterface);
    start();
}

// In HD a part of the world, which the camera flies over; in SD a picture with flames
void TitleScreen::start() {
    theClient().miniMenu.defaultCursor = -1;
    theClient().mouseCursor.show(theClient().mouseCursor.ofScripts);
    theClient().players.self = makeRef<Player>();
    theClient().players.self->xFine = theClient().players.self->yFine = 3000;
    if (!theClient().gl.enabled) {
        theClient().flames.load(theClient().archives.all[Archives::SPRITES]);
        theClient().setState(Client::TITLE);
        return;
    }
    if (theClient().camera.mode == Camera::LOCKED) {
        theClient().camera.view.x = theClient().camera.place.x << 7;
        theClient().camera.view.y = theClient().camera.place.y << 7;
    } else {
        theClient().camera.updateForLogin();
    }
    theClient().atmosphere.finishFade();
    theClient().mapLoader.loadLoginScreen();
    theClient().setState(Client::LOADING_TITLE_MAP);
}

void TitleScreen::draw() {
    if (theClient().interfaces.topLevelInterface != -1) InterfaceAnimation::update(theClient().interfaces.topLevelInterface);
    theClient().interfaceDrawing.draw();
    Raster::resetClip();
    theClient().padFocus.draw();  // not in the original
    theClient().gameLoop.undrawnCycles = 0;
}

struct TitleScreen::Hidden {
    int backgroundId = -1, logoId = -1;
    Ref<Sprite> background;
    Ref<IndexedSprite> logo;
};

namespace {

typedef TitleScreen::Hidden Hidden;

} // namespace

TitleScreen::TitleScreen() : hidden(new Hidden()) {}
TitleScreen::~TitleScreen() = default;

void TitleScreen::drawBackground() {
    Hidden& my = *hidden;
    const int height = theClient().canvasHeight, width = height * 956 / 503;
    my.background->renderResized((theClient().canvasWidth - width) / 2, 0, width, height);
    my.logo->renderTransparent(theClient().canvasWidth / 2 - my.logo->width / 2, 18);
}

void TitleScreen::load(Js5& archive) {
    Hidden& my = *hidden;
    if (my.background != nullptr) return;
    Raster::clear();
    my.background = SpriteFile::byId(archive, my.backgroundId).sprite();
    my.logo = SpriteFile::byId(archive, my.logoId).indexedSprite();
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
