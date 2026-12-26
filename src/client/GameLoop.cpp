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
#include "script/Cs1ScriptRunner.h"
#include "script/ScriptRunner.h"
#include "ui/Cheat.h"
#include "ui/Component.h"
#include "ui/Cross.h"
#include "ui/DelayedStateChange.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/MouseRecorder.h"
#include "ui/MouseWheel.h"
#include "ui/OverheadChat.h"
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

// The user's click on the world or the minimap

void walkTo(int x, int y) {
    const bool isStaffKeyDown = LoginManager::staffModLevel > 0 && Keyboard::pressedKeys[Keyboard::KEY_CTRL] && Keyboard::pressedKeys[Keyboard::KEY_SHIFT];
    if (isStaffKeyDown && MouseWheel::wheelRotation != 0) {
        const PathingEntity::Step& at = PlayerList::self->steps[0];
        Cheat::teleport(at.x + Camera::originX, at.y + Camera::originY, std::max(0, std::min(Player::plane - MouseWheel::wheelRotation, 3)));
    }
    const bool isTile = x != -1;
    const int worldX = Camera::originX + x, worldY = Camera::originY + y;
    Packet& out = *Protocol::outboundBuffer;
    if (isStaffKeyDown) {
        if (isTile) Cheat::teleport(worldX, worldY, Player::plane);
        MiniMenu::tileTargetState = MiniMenu::tileChoiceState = 0;
    } else if (MiniMenu::tileTargetState == 2) {
        if (isTile) {
            out.p1isaac(ClientProt::USE_ON_TILE);
            out.mp4(MiniMenu::targetInterfaceId);
            out.p2add(worldX);
            out.ip2add(MiniMenu::targetChildId);
            out.p2add(worldY);
            Cross::show(Cross::WALK);
        }
        MiniMenu::tileTargetState = 0;
    } else if (MiniMenu::tileChoiceState == 2) {
        if (isTile) {
            out.p1isaac(ClientProt::CHOOSE_TILE);
            out.p2(worldY);
            out.p2(worldX);
            Cross::show(Cross::WALK);
        }
        MiniMenu::tileChoiceState = 0;
    } else if (isTile && MiniMenu::tileTargetState == 0 && MiniMenu::tileChoiceState == 0) {
        if (PathFinder::walkToOrNear(x, y, PathFinder::CLICK)) Cross::show(Cross::WALK);
    }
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
    OverheadChat::loop();
    if (WorldMap::component != nullptr) WorldMap::updateZoomAndScroll();
    VarpDomain::update();
    DelayedStateChange::applyAll();
    Cross::update();
    undrawnCycles++;

    MiniMenu::updatePressedItem();
    MiniMenu::updateHeldItem();
    InterfaceList::dragParentFound = false;
    InterfaceList::dragTargetComponent = nullptr;
    InterfaceList::dragSourceFound = false;
    const Ref<Component> hoveredBefore = InterfaceList::hoveredComponent, tooltipBefore = InterfaceList::tooltipComponent;
    InterfaceList::hoveredComponent = InterfaceList::tooltipComponent = nullptr;
    WorldMap::component = nullptr;
    InterfaceList::readKeys();
    InterfaceList::updateAll();
    InterfaceList::runRequests();
    if (WorldMap::component == nullptr) InterfaceList::worldMapDragState = 0;
    if (Cs1ScriptRunner::draggedComponent != nullptr) Cs1ScriptRunner::updateComponentDrag();
    walkTo(MiniMenu::clickTileX, MiniMenu::clickTileY);
    MiniMenu::clickTileX = -1;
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
    if (!Cs1ScriptRunner::isMenuOpen) {
        if (MiniMenu::clickProcessingState != 0) {
            ScriptRunner::interfaceMouseX = Mouse::lastHandledClickX;
            ScriptRunner::interfaceMouseY = Mouse::lastHandledClickY;
        } else if (Mouse::clickButton == 0) {
            ScriptRunner::interfaceMouseX = Mouse::lastMouseX;
            ScriptRunner::interfaceMouseY = Mouse::lastMouseY;
        } else {
            ScriptRunner::interfaceMouseX = Mouse::clickX;
            ScriptRunner::interfaceMouseY = Mouse::clickY;
        }
        MiniMenu::size = 1;
        MiniMenu::ops[0] = LocalizedText::CANCEL;
        MiniMenu::opBases[0] = "";
        MiniMenu::actions[0] = 1005;
        MiniMenu::cursors[0] = MiniMenu::defaultCursorId;
    }
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::updateAnimations(InterfaceList::topLevelInterface);
    }
    for (int i = 0; i < InterfaceList::rectangles; i++) {
        if (InterfaceList::rectangleDirty[i]) {
            InterfaceList::rectangleRedraw[i] = true;
        }
        InterfaceList::rectangleDirtySnapshot[i] = InterfaceList::rectangleDirty[i];
        InterfaceList::rectangleDirty[i] = false;
    }
    MiniMenu::tooltipComponent = nullptr;
    Cs1ScriptRunner::gameSceneTooltipX = -1;
    InterfaceList::viewportX = -1;
    InterfaceList::mouseOverInventoryInterface = nullptr;
    if (GlRenderer::enabled) {
        ScriptRunner::glSceneNeedsRender = true;
    }
    InterfaceList::currentRenderLoop = client::loop;
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::rectangles = 0;
        Cs1ScriptRunner::renderTopLevelInterface();
    }
    Raster::resetClip();
    MiniMenu::sort();
    if (Cs1ScriptRunner::isMenuOpen) {
        if (InterfaceList::useStyledMenu) {
            MiniMenu::drawB();
        } else {
            MiniMenu::drawA();
        }
    } else if (MiniMenu::tooltipComponent != nullptr) {
        MiniMenu::renderTooltip(MiniMenu::tooltipComponent, Cs1ScriptRunner::tooltipRenderY, Cs1ScriptRunner::tooltipRenderX);
    } else if (Cs1ScriptRunner::gameSceneTooltipX != -1) {
        MiniMenu::renderTooltip(nullptr, InterfaceList::viewportX, Cs1ScriptRunner::gameSceneTooltipX);
    }
    PadFocus::draw();
    int cursor = Cs1ScriptRunner::isMenuOpen ? -1 : MiniMenu::activeCursor();
    if (cursor == -1) cursor = ScriptRunner::scriptCursorId;
    InterfaceList::setCursor(cursor);
    if (MiniMenu::tileTargetState == 1) {
        MiniMenu::tileTargetState = 2;
    }
    if (MiniMenu::tileChoiceState == 1) {
        MiniMenu::tileChoiceState = 2;
    }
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
