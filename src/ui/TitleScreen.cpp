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

namespace {

int s_backgroundId = -1, s_logoId = -1;
Ref<Sprite> s_background;
Ref<IndexedSprite> s_logo;

} // namespace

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
        Flames::load(theClient().archives.all[Archives::SPRITES]);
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
    InterfaceDrawing::draw();
    Raster::resetClip();
    PadFocus::draw();  // not in the original
    theClient().gameLoop.undrawnCycles = 0;
}

void TitleScreen::drawBackground() {
    const int height = theClient().canvasHeight, width = height * 956 / 503;
    s_background->renderResized((theClient().canvasWidth - width) / 2, 0, width, height);
    s_logo->renderTransparent(theClient().canvasWidth / 2 - s_logo->width / 2, 18);
}

void TitleScreen::load(Js5& archive) {
    if (s_background != nullptr) return;
    Raster::clear();
    s_background = SpriteFile::byId(archive, s_backgroundId).sprite();
    s_logo = SpriteFile::byId(archive, s_logoId).indexedSprite();
    drawBackground();
}

void TitleScreen::clear() {
    s_background = nullptr;
    s_logo = nullptr;
}

void TitleScreen::init(Js5& archive) {
    s_backgroundId = archive.getGroupId("titlebg");
    s_logoId = archive.getGroupId("logo");
}

int TitleScreen::getReady(Js5& archive) { return archive.isFileReady(s_backgroundId) + archive.isFileReady(s_logoId); }

} // namespace rt4
