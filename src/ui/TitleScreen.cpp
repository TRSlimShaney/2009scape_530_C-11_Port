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

bool TitleScreen::loaded;
Ref<Sprite> TitleScreen::titleBg;
Ref<IndexedSprite> TitleScreen::logo;
int TitleScreen::bgId = -1;
int TitleScreen::logoId = -1;

void TitleScreen::open() {
    InterfaceList::closeAll();
    InterfaceList::topLevelInterface = LoginManager::loginScreenId;
    InterfaceLayout::fitAll(false);
    ScreenAreas::redrawAll();
    InterfaceList::runOnLoadScripts(InterfaceList::topLevelInterface);
    start();
}

// In HD a part of the world, which the camera flies over; in SD a picture with flames
void TitleScreen::start() {
    MiniMenu::defaultCursor = -1;
    MouseCursor::show(MouseCursor::ofScripts);
    PlayerList::self = makeRef<Player>();
    PlayerList::self->xFine = PlayerList::self->yFine = 3000;
    if (!GlRenderer::enabled) {
        Flames::load(Archives::all[Archives::SPRITES]);
        Client::setState(Client::TITLE);
        return;
    }
    if (Camera::mode == Camera::LOCKED) {
        Camera::view.x = Camera::place.x << 7;
        Camera::view.y = Camera::place.y << 7;
    } else {
        Camera::updateForLogin();
    }
    Atmosphere::finishFade();
    MapLoader::loadLoginScreen();
    Client::setState(Client::LOADING_TITLE_MAP);
}

void TitleScreen::draw() {
    if (InterfaceList::topLevelInterface != -1) InterfaceAnimation::update(InterfaceList::topLevelInterface);
    InterfaceDrawing::draw();
    Raster::resetClip();
    PadFocus::draw();  // not in Java
    GameLoop::undrawnCycles = 0;
}

void TitleScreen::load(Ref<Js5> archive) {
    if (loaded) {
        return;
    }
    Raster::clear();
    int height = GameShell::canvasHeight;
    int width = height * 956 / 503;
    titleBg = SpriteFile::byId(archive, bgId).sprite();
    titleBg->renderResized((GameShell::canvasWidth - width) / 2, 0, width, height);
    logo = SpriteFile::byId(archive, logoId).indexedSprite();
    logo->renderTransparent(GameShell::canvasWidth / 2 - logo->width / 2, 18);
    loaded = true;
}

void TitleScreen::clear() {
    if (loaded) {
        logo = nullptr;
        loaded = false;
        titleBg = nullptr;
    }
}

void TitleScreen::init(Ref<Js5> archive) {
    bgId = archive->getGroupId("titlebg");
    logoId = archive->getGroupId("logo");
}

int TitleScreen::getReady(Ref<Js5> archive) {
    int ready = 0;
    if (archive->isFileReady(bgId)) {
        ready++;
    }
    if (archive->isFileReady(logoId)) {
        ready++;
    }
    return ready;
}

int TitleScreen::getTotal() {
    return 2;
}

} // namespace rt4
