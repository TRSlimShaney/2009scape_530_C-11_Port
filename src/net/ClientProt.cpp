#include "net/ClientProt.h"

#include <algorithm>

#include "client/client.h"
#include "client/GameShell.h"
#include "config/Preferences.h"
#include "config/ServerActiveProperties.h"
#include "core/Buffer.h"
#include "core/HashTable.h"
#include "core/Text.h"
#include "core/LocalizedText.h"
#include "core/Node.h"
#include "core/Packet.h"
#include "net/Connection.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Chat.h"
#include "ui/Component.h"
#include "ui/ComponentPointer.h"
#include "ui/DisplayMode.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "world/Camera.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

bool ClientProt::isForServer(const Component& button) {
    enum { LOGOUT = 205 };
    if (button.clientCode == LOGOUT) Protocol::logoutTimer = 250;
    return button.clientCode <= 0 || button.clientCode == LOGOUT;
}

void ClientProt::sendButtonClick(Text opBase, int childId, int op, int componentId) {
    Ref<Component> component = InterfaceList::getComponent(componentId, childId);
    if (component == nullptr) {
        return;
    }
    if (component->onOptionClick != nullptr) {
        Ref<HookRequest> hookRequest = makeRef<HookRequest>();
        hookRequest->arguments = component->onOptionClick;
        hookRequest->source = component;
        hookRequest->opBase = opBase;
        hookRequest->op = op;
        ScriptRunner::run(hookRequest);
    }
    if (!isForServer(*component) || !InterfaceList::getServerActiveProperties(*component)->isButtonEnabled(op - 1)) return;
    static const int OPCODES[] = {155, 196, 124, 199, 234, 168, 166, 64, 53, 9};
    if (op < 1 || op > 10) return;
    Protocol::outboundBuffer->p1isaac(OPCODES[op - 1]);
    Protocol::outboundBuffer->p4(componentId);
    Protocol::outboundBuffer->p2(childId);
}

void ClientProt::sendMovePacket(PathFinder::Reason reason) {
    const std::vector<PathFinder::Turn>& path = PathFinder::path;
    const int length = std::min((int)path.size(), 25);
    Packet& out = *Protocol::outboundBuffer;
    if (reason == PathFinder::CLICK) out.p1isaac(MOVE_GAMECLICK);
    else if (reason == PathFinder::MINIMAP_CLICK) out.p1isaac(MOVE_MINIMAPCLICK);
    else out.p1isaac(MOVE_TO_TARGET);
    // More follows a click on the minimap.
    out.p1(length * 2 + 3 + (reason == PathFinder::MINIMAP_CLICK ? 14 : 0));

    const PathFinder::Turn first = path.back();
    out.p1add(Keyboard::pressedKeys[Keyboard::KEY_CTRL] ? 1 : 0);
    out.p2(Camera::originX + first.x);
    out.p2add(Camera::originY + first.y);
    for (int i = 1; i < length; i++) {
        const PathFinder::Turn& turn = path[path.size() - 1 - i];
        out.p1add(turn.x - first.x);
        out.p1sub(turn.y - first.y);
    }
    MiniMap::flagX = path[0].x;
    MiniMap::flagY = path[0].y;
}

void ClientProt::closeWidget() {
    Protocol::outboundBuffer->p1isaac(CLOSE_MODAL);
    for (Ref<ComponentPointer> pointer = InterfaceList::openInterfaces->head(); pointer != nullptr; pointer = InterfaceList::openInterfaces->next()) {
        if (pointer->type == 0) {
            InterfaceList::closeInterface(true, pointer);
        }
    }
    InterfaceList::endPleaseWait();
}

void ClientProt::clickPlayerOption(int option, Text playerName) {
    const Text name = playerName.toPlayerName().toTitleCase();
    Packet& out = *Protocol::outboundBuffer;
    for (int i = 0; i < PlayerList::size; i++) {
        const int id = PlayerList::ids[i];
        const Ref<Player> player = PlayerList::players[id];
        if (player == nullptr || player->username == nullptr || !player->username.equalsIgnoreCase(name)) continue;
        PathFinder::walkNextTo(player->steps[0].x, player->steps[0].y);
        if (option == 1 || option == 4 || option == 7) {
            out.p1isaac(option == 1 ? 68 : option == 4 ? 180 : 114);
            out.ip2add(id);
        } else if (option == 5 || option == 6) {
            out.p1isaac(option == 5 ? 4 : 133);
            out.ip2(id);
        }
        return;
    }
    Chat::add("", 0, LocalizedText::UNABLETOFIND + name);
}

void ClientProt::sendWindowDetails() {
    Protocol::outboundBuffer->p1isaac(WINDOW_STATUS);
    Protocol::outboundBuffer->p1(DisplayMode::getWindowMode());
    Protocol::outboundBuffer->p2(GameShell::canvasWidth);
    Protocol::outboundBuffer->p2(GameShell::canvasHeight);
    Protocol::outboundBuffer->p1(Preferences::antiAliasingMode);
}

void ClientProt::ping(bool force) {
    if (client::gameState != 30 && client::gameState != 25) {
        return;
    }
    Protocol::ticksSinceWrite++;
    if (Protocol::ticksSinceWrite < 50 && !force) {
        return;
    }
    Protocol::ticksSinceWrite = 0;
    if (!LoginManager::pingFailed && Protocol::socket != nullptr) {
        Protocol::outboundBuffer->p1isaac(NO_TIMEOUT);
        try {
            Protocol::socket->write(Protocol::outboundBuffer->data.data(), Protocol::outboundBuffer->offset);
            Protocol::outboundBuffer->offset = 0;
        } catch (const jvm::IOException&) {
            LoginManager::pingFailed = true;
        }
    }
}

} // namespace rt4
