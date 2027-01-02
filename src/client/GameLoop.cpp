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
#include "ui/MapLoadingScreen.h"
#include "ui/MiniMap.h"
#include "ui/HeldItem.h"
#include "ui/MiniMenu.h"
#include "world/TilePick.h"
#include "ui/Mouse.h"
#include "ui/MouseRecorder.h"
#include "ui/Overheads.h"
#include "ui/WorldMap.h"
#include "ui/CameraKeys.h"
#include "ui/InterfaceInput.h"
#include "ui/InterfaceAnimation.h"
#include "ui/ScreenAreas.h"
#include "ui/MouseCursor.h"
#include "ui/NativeLayout.h"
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

void sendClick(Client& client, Packet& out) {
    if (client.mouse.clickButton == 0) return;
    const int time = (int)std::min<int64_t>((client.mouse.clickTime - client.mouse.prevClickTime) / 50, 32767);
    client.mouse.prevClickTime = client.mouse.clickTime;
    const int x = std::max(0, std::min(client.mouse.clickX, 65535)), y = std::max(0, std::min(client.mouse.clickY, 65535));
    out.p1isaac(ClientProt::EVENT_MOUSE_CLICK);
    out.ip2add((client.mouse.clickButton == 2 ? 1 << 15 : 0) | time);
    out.mp4(x | y << 16);
}

bool isCameraKeyDown(Client& client) {
    static const int KEYS[] = {Keyboard::KEY_LEFT, Keyboard::KEY_RIGHT, Keyboard::KEY_UP, Keyboard::KEY_DOWN};
    return std::any_of(std::begin(KEYS), std::end(KEYS), [&client](int key) -> bool {
        if (!client.preferences.keyboardCameraEnabled) return (bool)client.keyboard.pressedKeys.at(key);
        return std::any_of(client.interfaceInput.typed.begin(), client.interfaceInput.typed.end(), [&](const InterfaceInput::Key& typed) { return typed.code == key; });
    });
}

} // namespace

struct GameLoop::Hidden {
    bool wasFocused = true;
    int cameraDelay = 0;
};

namespace {

typedef GameLoop::Hidden Hidden;

void sendCamera(Client& client, Hidden& my, Packet& out) {
    if (my.cameraDelay > 0) my.cameraDelay--;
    if (isCameraKeyDown(client)) client.gameLoop.isCameraMoved = true;
    if (!client.gameLoop.isCameraMoved || my.cameraDelay > 0) return;
    my.cameraDelay = CAMERA_DELAY;
    client.gameLoop.isCameraMoved = false;
    out.p1isaac(ClientProt::EVENT_CAMERA_POSITION);
    out.p2add(truncToInt(client.camera.pitch));
    out.ip2(truncToInt(client.camera.yaw));
}

void sendFocus(Client& client, Hidden& my, Packet& out) {
    if (client.focus == my.wasFocused) return;
    my.wasFocused = client.focus;
    out.p1isaac(ClientProt::EVENT_APPLET_FOCUS);
    out.p1(my.wasFocused ? 1 : 0);
}

void sendPreferences(Client& client, Packet& out) {
    if (client.preferences.sentToServer) return;
    out.p1isaac(ClientProt::PREFERENCES);
    out.p4(client.preferences.toBits());
    client.preferences.sentToServer = true;
}

} // namespace

GameLoop::GameLoop(Client& client) : client_(client), hidden(new Hidden()) {}
GameLoop::~GameLoop() = default;

void GameLoop::reset() {
    Hidden& my = *hidden;
    my.wasFocused = true;
    isCameraMoved = true;
}

void GameLoop::update() {
    Hidden& my = *hidden;
    if (client_.protocol.logoutTimer > 0) client_.protocol.logoutTimer--;
    if (client_.user.rebootTimer > 1) {
        client_.user.rebootTimer--;
        client_.interfaces.miscTransmitAt = client_.interfaces.transmitTimer;
    }
    if (client_.login.pingFailed) {
        client_.login.pingFailed = false;
        client_.protocol.handleConnectionLost();
        return;
    }
    client_.reflectionCheck.answerAll(client_.protocol.outboundBuffer);
    for (int i = 0; i < 100 && client_.protocol.readPacket(); i++) {}
    if (client_.state != Client::PLAYING) return;

    Packet& out = client_.protocol.outboundBuffer;
    client_.mouseRecorder.send(out);
    sendClick(client_, out);
    sendCamera(client_, my, out);
    sendFocus(client_, my, out);
    sendPreferences(client_, out);

    client_.mapLoader.updateLevel();
    if (client_.state != Client::PLAYING) return;
    client_.locChanges.update();
    client_.soundPlayer.update();
    client_.musicPlayer.update();
    if (++client_.login.ticksSinceLastPacket > MAX_SILENCE) {
        client_.protocol.handleConnectionLost();
        return;
    }
    client_.players.update();
    client_.npcs.update();
    Overheads::update(client_);
    if (client_.worldMap.component != nullptr) client_.worldMap.update();
    client_.varps.update();
    client_.stateChanges.applyAll();
    client_.cross.update();
    undrawnCycles++;

    client_.heldItem.update();
    client_.dragging.startSearch();
    NativeLayout::update(client_);  // not in the original
    client_.interfaceInput.begin();
    client_.cameraKeys.begin();
    client_.interfaceInput.update();
    client_.interfaceInput.runScripts();
    client_.dragging.update();
    client_.tilePick.update();
    client_.miniMenu.handleClick();
    client_.interfaceInput.end();
    client_.cameraKeys.loop();

    client_.camera.update();
    if (client_.mouse.idleLoops > IDLE_LIMIT && client_.keyboard.idleLoops > IDLE_LIMIT) {
        client_.protocol.logoutTimer = 250;
        client_.mouse.idleLoops = IDLE_LIMIT - 500;
        out.p1isaac(ClientProt::IDLE);
    }
    client_.miniMap.drift();
    client_.protocol.flush();
}

void GameLoop::draw() {
    if (!client_.miniMenu.isOpen) {
        if (client_.miniMenu.waiting != MiniMenu::NOTHING) {
            client_.interfaceInput.mouseX = client_.miniMenu.waitingX;
            client_.interfaceInput.mouseY = client_.miniMenu.waitingY;
        } else if (client_.mouse.clickButton == 0) {
            client_.interfaceInput.mouseX = client_.mouse.lastMouseX;
            client_.interfaceInput.mouseY = client_.mouse.lastMouseY;
        } else {
            client_.interfaceInput.mouseX = client_.mouse.clickX;
            client_.interfaceInput.mouseY = client_.mouse.clickY;
        }
        client_.miniMenu.clear();
    }
    if (client_.interfaces.topLevelInterface != -1) InterfaceAnimation::update(client_, client_.interfaces.topLevelInterface);
    client_.interfaceDrawing.draw();
    Raster::resetClip(client_);
    client_.miniMenu.sort();
    if (client_.miniMenu.isOpen) client_.miniMenu.draw();
    else client_.interfaceDrawing.drawTooltip();
    client_.padFocus.draw();
    client_.mapLoadingScreen.drawLeaving();
    int cursor = client_.miniMenu.isOpen ? -1 : client_.miniMenu.top().cursor;
    if (cursor == -1) cursor = client_.mouseCursor.ofScripts;
    client_.mouseCursor.show(cursor);
    if (client_.cheats.rectDebug == 3) {
        for (int i = 0; i < client_.screenAreas.count; i++) {
            const ScreenAreas::Area& area = client_.screenAreas.all[i];
            if (area.isDrawn || area.isChanged) Raster::fillRectAlpha(client_, area.x, area.y, area.width, area.height, area.isDrawn ? 0xFF00FF : 0xFF0000, 128);
        }
    }
    client_.areaSounds.update(undrawnCycles, client_.players.self->xFine, client_.players.self->yFine, client_.user.plane);
    undrawnCycles = 0;
}

} // namespace rt4
