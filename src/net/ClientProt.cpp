#include "net/ClientProt.h"

#include <algorithm>
#include <vector>

#include "client/Client.h"
#include "client/GameShell.h"
#include "config/Preferences.h"
#include "config/ServerActiveProperties.h"
#include "core/Buffer.h"
#include "core/Errors.h"
#include "core/Object.h"
#include "core/Text.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "net/Connection.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Chat.h"
#include "ui/Component.h"
#include "ui/OpenInterfaces.h"
#include "ui/DisplayMode.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "world/Camera.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

bool ClientProt::isForServer(const Component& button) {
    enum { LOGOUT = 205 };
    if (button.clientCode == LOGOUT) theClient().protocol.logoutTimer = 250;
    return button.clientCode <= 0 || button.clientCode == LOGOUT;
}

void ClientProt::sendButtonClick(const Text& opBase, int childId, int op, int componentId) {
    Ref<Component> component = theClient().interfaces.getComponent(componentId, childId);
    if (component == nullptr) {
        return;
    }
    if (component->onOptionClick != nullptr) {
        HookRequest request(component, component->onOptionClick);
        request.opBase = opBase;
        request.op = op;
        ScriptRunner::run(request);
    }
    if (!isForServer(*component) || !theClient().interfaces.getServerActiveProperties(*component).isButtonEnabled(op - 1)) return;
    static const int OPCODES[] = {155, 196, 124, 199, 234, 168, 166, 64, 53, 9};
    if (op < 1 || op > 10) return;
    theClient().protocol.outboundBuffer.p1isaac(OPCODES[op - 1]);
    theClient().protocol.outboundBuffer.p4(componentId);
    theClient().protocol.outboundBuffer.p2(childId);
}

void ClientProt::sendMovePacket(PathFinder::Reason reason) {
    const std::vector<PathFinder::Turn>& path = theClient().pathFinder.path;
    const int length = std::min((int)path.size(), 25);
    Packet& out = theClient().protocol.outboundBuffer;
    if (reason == PathFinder::CLICK) out.p1isaac(MOVE_GAMECLICK);
    else if (reason == PathFinder::MINIMAP_CLICK) out.p1isaac(MOVE_MINIMAPCLICK);
    else out.p1isaac(MOVE_TO_TARGET);
    // More follows a click on the minimap.
    out.p1(length * 2 + 3 + (reason == PathFinder::MINIMAP_CLICK ? 14 : 0));

    const PathFinder::Turn first = path.back();
    out.p1add(theClient().keyboard.pressedKeys.at(Keyboard::KEY_CTRL) ? 1 : 0);
    out.p2(theClient().camera.originX + first.x);
    out.p2add(theClient().camera.originY + first.y);
    for (int i = 1; i < length; i++) {
        const PathFinder::Turn& turn = path[path.size() - 1 - i];
        out.p1add(turn.x - first.x);
        out.p1sub(turn.y - first.y);
    }
    theClient().miniMap.flagX = path[0].x;
    theClient().miniMap.flagY = path[0].y;
}

void ClientProt::closeWidget() {
    theClient().protocol.outboundBuffer.p1isaac(CLOSE_MODAL);
    theClient().interfaces.openInterfaces.each([](const OpenInterface& opened) {
        if (opened.type == 0) theClient().interfaces.close(opened, true);
    });
    theClient().interfaces.endPleaseWait();
}

void ClientProt::clickPlayerOption(int option, const Text& playerName) {
    const Text name = playerName.toPlayerName().toTitleCase();
    Packet& out = theClient().protocol.outboundBuffer;
    for (int i = 0; i < theClient().players.size; i++) {
        const int id = theClient().players.ids[i];
        const Ref<Player> player = theClient().players.players.at(id);
        if (player == nullptr || player->username == nullptr || !player->username.equalsIgnoreCase(name)) continue;
        theClient().pathFinder.walkNextTo(player->steps[0].x, player->steps[0].y);
        if (option == 1 || option == 4 || option == 7) {
            out.p1isaac(option == 1 ? 68 : option == 4 ? 180 : 114);
            out.ip2add(id);
        } else if (option == 5 || option == 6) {
            out.p1isaac(option == 5 ? 4 : 133);
            out.ip2(id);
        }
        return;
    }
    theClient().chat.add("", 0, LocalizedText::of(Phrase::UNABLETOFIND) + name);
}

void ClientProt::sendWindowDetails() {
    theClient().protocol.outboundBuffer.p1isaac(WINDOW_STATUS);
    theClient().protocol.outboundBuffer.p1(theClient().displayMode.getWindowMode());
    theClient().protocol.outboundBuffer.p2(theClient().canvasWidth);
    theClient().protocol.outboundBuffer.p2(theClient().canvasHeight);
    theClient().protocol.outboundBuffer.p1(theClient().preferences.antiAliasingMode);
}

void ClientProt::ping(bool force) {
    if (theClient().state != Client::PLAYING && theClient().state != Client::LOADING_MAP) {
        return;
    }
    theClient().protocol.ticksSinceWrite++;
    if (theClient().protocol.ticksSinceWrite < 50 && !force) {
        return;
    }
    theClient().protocol.ticksSinceWrite = 0;
    if (!theClient().login.pingFailed && theClient().protocol.socket != nullptr) {
        theClient().protocol.outboundBuffer.p1isaac(NO_TIMEOUT);
        try {
            theClient().protocol.socket->write(theClient().protocol.outboundBuffer.data.data(), theClient().protocol.outboundBuffer.offset);
            theClient().protocol.outboundBuffer.offset = 0;
        } catch (const IoError&) {
            theClient().login.pingFailed = true;
        }
    }
}

} // namespace rt4
