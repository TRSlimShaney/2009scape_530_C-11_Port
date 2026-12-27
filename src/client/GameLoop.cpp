#include "client/GameLoop.h"

#include <algorithm>
#include <cstdint>

#include "audio/AreaSoundManager.h"
#include "audio/MusicPlayer.h"
#include "audio/SoundPlayer.h"
#include "client/GameShell.h"
#include "client/Client.h"
#include "config/Preferences.h"
#include "config/VarpDomain.h"
#include "core/Arithmetic.h"
#include "core/LocalizedText.h"
#include "core/Object.h"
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
#include "ui/Overheads.h"
#include "ui/WorldMap.h"
#include "ui/InterfaceInput.h"
#include "ui/InterfaceAnimation.h"
#include "ui/ScreenAreas.h"
#include "ui/MouseCursor.h"
#include "world/Camera.h"
#include "world/LocChanges.h"
#include "world/MapLoader.h"
#include "world/NpcList.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/User.h"

namespace rt4 {

namespace {

const int MAX_SILENCE = 750;       // cycles without news from the server, until the connection counts as lost
const int CAMERA_DELAY = 20;       // cycles between two messages about it
const int IDLE_LIMIT = 15000;      // cycles without the user, until the player leaves

// What the server is told about the user

void sendClick(Packet& out) {
    if (theClient().mouse.clickButton == 0) return;
    const int time = (int)std::min<int64_t>((theClient().mouse.clickTime - theClient().mouse.prevClickTime) / 50, 32767);
    theClient().mouse.prevClickTime = theClient().mouse.clickTime;
    const int x = std::max(0, std::min(theClient().mouse.clickX, 65535)), y = std::max(0, std::min(theClient().mouse.clickY, 65535));
    out.p1isaac(ClientProt::EVENT_MOUSE_CLICK);
    out.ip2add((theClient().mouse.clickButton == 2 ? 1 << 15 : 0) | time);
    out.mp4(x | y << 16);
}

bool isCameraKeyDown() {
    static const int KEYS[] = {Keyboard::KEY_LEFT, Keyboard::KEY_RIGHT, Keyboard::KEY_UP, Keyboard::KEY_DOWN};
    return std::any_of(std::begin(KEYS), std::end(KEYS), [](int key) -> bool {
        if (!theClient().preferences.keyboardCameraEnabled) return (bool)theClient().keyboard.pressedKeys.at(key);
        return std::any_of(theClient().interfaceInput.typed.begin(), theClient().interfaceInput.typed.end(), [&](const InterfaceInput::Key& typed) { return typed.code == key; });
    });
}

} // namespace

struct GameLoop::Hidden {
    bool wasFocused = true;
    int cameraDelay = 0;
};

namespace {

typedef GameLoop::Hidden Hidden;

void sendCamera(Hidden& my, Packet& out) {
    if (my.cameraDelay > 0) my.cameraDelay--;
    if (isCameraKeyDown()) theClient().gameLoop.isCameraMoved = true;
    if (!theClient().gameLoop.isCameraMoved || my.cameraDelay > 0) return;
    my.cameraDelay = CAMERA_DELAY;
    theClient().gameLoop.isCameraMoved = false;
    out.p1isaac(ClientProt::EVENT_CAMERA_POSITION);
    out.p2add(truncToInt(theClient().camera.pitch));
    out.ip2(truncToInt(theClient().camera.yaw));
}

void sendFocus(Hidden& my, Packet& out) {
    if (theClient().focus == my.wasFocused) return;
    my.wasFocused = theClient().focus;
    out.p1isaac(ClientProt::EVENT_APPLET_FOCUS);
    out.p1(my.wasFocused ? 1 : 0);
}

void sendPreferences(Packet& out) {
    if (theClient().preferences.sentToServer) return;
    out.p1isaac(ClientProt::PREFERENCES);
    out.p4(theClient().preferences.toBits());
    theClient().preferences.sentToServer = true;
}

} // namespace

GameLoop::GameLoop() : hidden(new Hidden()) {}
GameLoop::~GameLoop() = default;

void GameLoop::reset() {
    Hidden& my = *hidden;
    my.wasFocused = true;
    isCameraMoved = true;
}

void GameLoop::update() {
    Hidden& my = *hidden;
    if (theClient().protocol.logoutTimer > 0) theClient().protocol.logoutTimer--;
    if (theClient().user.rebootTimer > 1) {
        theClient().user.rebootTimer--;
        theClient().interfaces.miscTransmitAt = theClient().interfaces.transmitTimer;
    }
    if (theClient().login.pingFailed) {
        theClient().login.pingFailed = false;
        theClient().protocol.handleConnectionLost();
        return;
    }
    theClient().reflectionCheck.answerAll(theClient().protocol.outboundBuffer);
    for (int i = 0; i < 100 && theClient().protocol.readPacket(); i++) {}
    if (theClient().state != Client::PLAYING) return;

    Packet& out = theClient().protocol.outboundBuffer;
    theClient().mouseRecorder.send(out);
    sendClick(out);
    sendCamera(my, out);
    sendFocus(my, out);
    sendPreferences(out);

    theClient().mapLoader.updateLevel();
    if (theClient().state != Client::PLAYING) return;
    theClient().locChanges.update();
    theClient().soundPlayer.update();
    theClient().musicPlayer.update();
    if (++theClient().login.ticksSinceLastPacket > MAX_SILENCE) {
        theClient().protocol.handleConnectionLost();
        return;
    }
    theClient().players.update();
    theClient().npcs.update();
    Overheads::update();
    if (theClient().worldMap.component != nullptr) theClient().worldMap.update();
    theClient().varps.update();
    theClient().stateChanges.applyAll();
    theClient().cross.update();
    undrawnCycles++;

    theClient().heldItem.update();
    theClient().dragging.startSearch();
    theClient().interfaceInput.begin();
    theClient().interfaceInput.update();
    theClient().interfaceInput.runScripts();
    theClient().dragging.update();
    theClient().tilePick.update();
    theClient().miniMenu.handleClick();
    theClient().interfaceInput.end();

    theClient().camera.update();
    if (theClient().mouse.idleLoops > IDLE_LIMIT && theClient().keyboard.idleLoops > IDLE_LIMIT) {
        theClient().protocol.logoutTimer = 250;
        theClient().mouse.idleLoops = IDLE_LIMIT - 500;
        out.p1isaac(ClientProt::IDLE);
    }
    theClient().miniMap.drift();
    theClient().protocol.flush();
}

void GameLoop::draw() {
    if (!theClient().miniMenu.isOpen) {
        if (theClient().miniMenu.waiting != MiniMenu::NOTHING) {
            theClient().interfaceInput.mouseX = theClient().miniMenu.waitingX;
            theClient().interfaceInput.mouseY = theClient().miniMenu.waitingY;
        } else if (theClient().mouse.clickButton == 0) {
            theClient().interfaceInput.mouseX = theClient().mouse.lastMouseX;
            theClient().interfaceInput.mouseY = theClient().mouse.lastMouseY;
        } else {
            theClient().interfaceInput.mouseX = theClient().mouse.clickX;
            theClient().interfaceInput.mouseY = theClient().mouse.clickY;
        }
        theClient().miniMenu.clear();
    }
    if (theClient().interfaces.topLevelInterface != -1) InterfaceAnimation::update(theClient().interfaces.topLevelInterface);
    theClient().interfaceDrawing.draw();
    Raster::resetClip();
    theClient().miniMenu.sort();
    if (theClient().miniMenu.isOpen) theClient().miniMenu.draw();
    else theClient().interfaceDrawing.drawTooltip();
    theClient().padFocus.draw();
    int cursor = theClient().miniMenu.isOpen ? -1 : theClient().miniMenu.top().cursor;
    if (cursor == -1) cursor = theClient().mouseCursor.ofScripts;
    theClient().mouseCursor.show(cursor);
    if (theClient().cheats.rectDebug == 3) {
        for (int i = 0; i < theClient().screenAreas.count; i++) {
            const ScreenAreas::Area& area = theClient().screenAreas.all[i];
            if (area.isDrawn || area.isChanged) Raster::fillRectAlpha(area.x, area.y, area.width, area.height, area.isDrawn ? 0xFF00FF : 0xFF0000, 128);
        }
    }
    theClient().areaSounds.update(undrawnCycles, theClient().players.self->xFine, theClient().players.self->yFine, theClient().user.plane);
    undrawnCycles = 0;
}

} // namespace rt4
