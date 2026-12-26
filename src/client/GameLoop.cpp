#include "client/GameLoop.h"

#include <algorithm>

#include "audio/AreaSoundManager.h"
#include "audio/MusicPlayer.h"
#include "audio/SoundPlayer.h"
#include "client/GameShell.h"
#include "client/client.h"
#include "config/Preferences.h"
#include "config/VarpDomain.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "gamepad/PadFocus.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "net/ClientProt.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "net/ReflectionCheck.h"
#include "ui/Dragging.h"
#include "ui/InterfaceDrawing.h"
#include "ui/Cheat.h"
#include "ui/Component.h"
#include "ui/Cross.h"
#include "ui/DelayedStateChange.h"
#include "ui/GameView.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/MiniMap.h"
#include "ui/HeldItem.h"
#include "ui/MiniMenu.h"
#include "world/TilePick.h"
#include "ui/Mouse.h"
#include "ui/MouseRecorder.h"
#include "ui/MouseWheel.h"
#include "ui/Overheads.h"
#include "ui/WorldMap.h"
#include "world/Camera.h"
#include "world/LocChanges.h"
#include "world/MapLoader.h"
#include "world/NpcList.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

int GameLoop::undrawnCycles = 0;
bool GameLoop::isCameraMoved = true;

namespace {

const int MAX_SILENCE = 750;       // cycles without news from the server, until the connection counts as lost
const int CAMERA_DELAY = 20;       // cycles between two messages about it
const int IDLE_LIMIT = 15000;      // cycles without the user, until the player leaves

bool s_wasFocused = true;
int s_cameraDelay = 0;

// What the server is told about the user

void sendClick(Packet& out) {
    if (Mouse::clickButton == 0) return;
    const int time = (int)std::min<int64_t>((Mouse::clickTime - Mouse::prevClickTime) / 50, 32767);
    Mouse::prevClickTime = Mouse::clickTime;
    const int x = std::max(0, std::min(Mouse::clickX, 65535)), y = std::max(0, std::min(Mouse::clickY, 65535));
    out.p1isaac(ClientProt::EVENT_MOUSE_CLICK);
    out.ip2add((Mouse::clickButton == 2 ? 1 << 15 : 0) | time);
    out.mp4(x | y << 16);
}

bool isCameraKeyDown() {
    static const int KEYS[] = {Keyboard::KEY_LEFT, Keyboard::KEY_RIGHT, Keyboard::KEY_UP, Keyboard::KEY_DOWN};
    return std::any_of(std::begin(KEYS), std::end(KEYS), [](int key) -> bool {
        if (!Preferences::keyboardCameraEnabled) return (bool)Keyboard::pressedKeys[key];
        const int* const typed = InterfaceList::keyCodes.begin();
        return std::find(typed, typed + InterfaceList::keyQueueSize, key) != typed + InterfaceList::keyQueueSize;
    });
}

void sendCamera(Packet& out) {
    if (s_cameraDelay > 0) s_cameraDelay--;
    if (isCameraKeyDown()) GameLoop::isCameraMoved = true;
    if (!GameLoop::isCameraMoved || s_cameraDelay > 0) return;
    s_cameraDelay = CAMERA_DELAY;
    GameLoop::isCameraMoved = false;
    out.p1isaac(ClientProt::EVENT_CAMERA_POSITION);
    out.p2add(truncToInt(Camera::pitch));
    out.ip2(truncToInt(Camera::yaw));
}

void sendFocus(Packet& out) {
    if (GameShell::focus == s_wasFocused) return;
    s_wasFocused = GameShell::focus;
    out.p1isaac(ClientProt::EVENT_APPLET_FOCUS);
    out.p1(s_wasFocused ? 1 : 0);
}

void sendPreferences(Packet& out) {
    if (Preferences::sentToServer) return;
    out.p1isaac(ClientProt::PREFERENCES);
    out.p4(Preferences::toInt());
    Preferences::sentToServer = true;
}

} // namespace

void GameLoop::reset() {
    s_wasFocused = true;
    isCameraMoved = true;
}

void GameLoop::update() {
    if (Protocol::logoutTimer > 0) Protocol::logoutTimer--;
    if (Player::rebootTimer > 1) {
        Player::rebootTimer--;
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
    }
    if (LoginManager::pingFailed) {
        LoginManager::pingFailed = false;
        Protocol::handleConnectionLost();
        return;
    }
    ReflectionCheck::answerAll(*Protocol::outboundBuffer);
    for (int i = 0; i < 100 && Protocol::readPacket(); i++) {}
    if (client::gameState != 30) return;

    const Ref<Packet> out = Protocol::outboundBuffer;
    MouseRecorder::send(*out);
    sendClick(*out);
    sendCamera(*out);
    sendFocus(*out);
    sendPreferences(*out);

    MapLoader::updateLevel();
    if (client::gameState != 30) return;
    LocChanges::update();
    SoundPlayer::update();
    MusicPlayer::update();
    if (++LoginManager::ticksSinceLastPacket > MAX_SILENCE) {
        Protocol::handleConnectionLost();
        return;
    }
    PlayerList::update();
    NpcList::update();
    Overheads::update();
    if (WorldMap::component != nullptr) WorldMap::updateZoomAndScroll();
    VarpDomain::update();
    DelayedStateChange::applyAll();
    Cross::update();
    undrawnCycles++;

    HeldItem::update();
    Dragging::startSearch();
    const Ref<Component> hoveredBefore = InterfaceList::hoveredComponent, tooltipBefore = InterfaceList::tooltipComponent;
    InterfaceList::hoveredComponent = InterfaceList::tooltipComponent = nullptr;
    WorldMap::component = nullptr;
    InterfaceList::readKeys();
    InterfaceList::updateAll();
    InterfaceList::runRequests();
    if (WorldMap::component == nullptr) InterfaceList::worldMapDragState = 0;
    Dragging::update();
    TilePick::update();
    MiniMenu::handleClick();
    InterfaceList::updateHover(hoveredBefore, tooltipBefore);

    Camera::update();
    if (Mouse::getIdleLoops() > IDLE_LIMIT && Keyboard::getIdleLoops() > IDLE_LIMIT) {
        Protocol::logoutTimer = 250;
        Mouse::setIdleLoops(IDLE_LIMIT - 500);
        out->p1isaac(ClientProt::IDLE);
    }
    MiniMap::drift();
    Protocol::flush();
}

void GameLoop::draw() {
    if (!MiniMenu::isOpen) {
        if (MiniMenu::waiting != MiniMenu::NOTHING) {
            InterfaceList::mouseX = MiniMenu::waitingX;
            InterfaceList::mouseY = MiniMenu::waitingY;
        } else if (Mouse::clickButton == 0) {
            InterfaceList::mouseX = Mouse::lastMouseX;
            InterfaceList::mouseY = Mouse::lastMouseY;
        } else {
            InterfaceList::mouseX = Mouse::clickX;
            InterfaceList::mouseY = Mouse::clickY;
        }
        MiniMenu::clear();
    }
    if (InterfaceList::topLevelInterface != -1) InterfaceList::updateAnimations(InterfaceList::topLevelInterface);
    InterfaceDrawing::draw();
    Raster::resetClip();
    MiniMenu::sort();
    if (MiniMenu::isOpen) MiniMenu::draw();
    else InterfaceDrawing::drawTooltip();
    PadFocus::draw();
    int cursor = MiniMenu::isOpen ? -1 : MiniMenu::top().cursor;
    if (cursor == -1) cursor = InterfaceList::scriptCursor;
    InterfaceList::setCursor(cursor);
    if (Cheat::rectDebug == 3) {
        for (int j = 0; j < InterfaceList::rectangles; j++) {
            if (InterfaceList::rectangleDirtySnapshot[j]) {
                Raster::fillRectAlpha(InterfaceList::rectangleX[j], InterfaceList::rectangleY[j], InterfaceList::rectangleWidth[j], InterfaceList::rectangleHeight[j], 16711935, 128);
            } else if (InterfaceList::rectangleRedraw[j]) {
                Raster::fillRectAlpha(InterfaceList::rectangleX[j], InterfaceList::rectangleY[j], InterfaceList::rectangleWidth[j], InterfaceList::rectangleHeight[j], 16711680, 128);
            }
        }
    }
    AreaSoundManager::update(undrawnCycles, PlayerList::self->xFine, PlayerList::self->yFine, Player::plane);
    undrawnCycles = 0;
}

} // namespace rt4
