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
#include "ui/MapLoadingScreen.h"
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

bool ClientProt::isForServer(Client& client, const Component& button) {
    enum { LOGOUT = 205 };
    if (button.clientCode == LOGOUT) client.protocol.logoutTimer = 250;
    client.mapLoadingScreen.clicked(button.id);  // not in the original
    return button.clientCode <= 0 || button.clientCode == LOGOUT;
}

void ClientProt::sendButtonClick(Client& client, const Text& opBase, int childId, int op, int componentId) {
    Ref<Component> component = client.interfaces.getComponent(componentId, childId);
    if (component == nullptr) {
        return;
    }
    if (component->scripts.has(ScriptCalls::OPTION_CLICK)) {
        HookRequest request(component, component->scripts.get(ScriptCalls::OPTION_CLICK));
        request.opBase = opBase;
        request.op = op;
        ScriptRunner::run(client, request);
    }
    if (!isForServer(client, *component) || !client.interfaces.getServerActiveProperties(*component).isButtonEnabled(op - 1)) return;
    static const int OPCODES[] = {155, 196, 124, 199, 234, 168, 166, 64, 53, 9};
    if (op < 1 || op > 10) return;
    client.protocol.outboundBuffer.p1isaac(OPCODES[op - 1]);
    client.protocol.outboundBuffer.p4(componentId);
    client.protocol.outboundBuffer.p2(childId);
}

void ClientProt::sendPlainClick(Client& client, const Component& button) {
    enum { OLD_BUTTON = 10, FIRST_OPTION = 155 };
    Packet& out = client.protocol.outboundBuffer;
    out.p1isaac(button.isNewer ? FIRST_OPTION : OLD_BUTTON);
    out.p4(button.id);
    if (button.isNewer) out.p2(-1);
}

void ClientProt::sendMovePacket(Client& client, PathFinder::Reason reason) {
    const std::vector<PathFinder::Turn>& path = client.pathFinder.path;
    const int length = std::min((int)path.size(), 25);
    Packet& out = client.protocol.outboundBuffer;
    if (reason == PathFinder::CLICK) out.p1isaac(MOVE_GAMECLICK);
    else if (reason == PathFinder::MINIMAP_CLICK) out.p1isaac(MOVE_MINIMAPCLICK);
    else out.p1isaac(MOVE_TO_TARGET);
    // More follows a click on the minimap.
    out.p1(length * 2 + 3 + (reason == PathFinder::MINIMAP_CLICK ? 14 : 0));

    const PathFinder::Turn first = path.back();
    out.p1add(client.keyboard.pressedKeys.at(Keyboard::KEY_CTRL) ? 1 : 0);
    out.p2(client.camera.originX + first.x);
    out.p2add(client.camera.originY + first.y);
    for (int i = 1; i < length; i++) {
        const PathFinder::Turn& turn = path[path.size() - 1 - i];
        out.p1add(turn.x - first.x);
        out.p1sub(turn.y - first.y);
    }
    client.miniMap.flagX = path[0].x;
    client.miniMap.flagY = path[0].y;
}

void ClientProt::closeWidget(Client& client) {
    client.protocol.outboundBuffer.p1isaac(CLOSE_MODAL);
    client.interfaces.openInterfaces.each([&client](const OpenInterface& opened) {
        if (opened.type == 0) client.interfaces.close(opened, true);
    });
    client.interfaces.endPleaseWait();
}

void ClientProt::clickPlayerOption(Client& client, int option, const Text& playerName) {
    const Text name = playerName.toPlayerName().toTitleCase();
    Packet& out = client.protocol.outboundBuffer;
    for (int i = 0; i < client.players.size; i++) {
        const int id = client.players.ids[i];
        const Ref<Player> player = client.players.players.at(id);
        if (player == nullptr || player->username == nullptr || !player->username.equalsIgnoreCase(name)) continue;
        client.pathFinder.walkNextTo(player->steps[0].x, player->steps[0].y);
        if (option == 1 || option == 4 || option == 7) {
            out.p1isaac(option == 1 ? 68 : option == 4 ? 180 : 114);
            out.ip2add(id);
        } else if (option == 5 || option == 6) {
            out.p1isaac(option == 5 ? 4 : 133);
            out.ip2(id);
        }
        return;
    }
    client.chat.add("", 0, LocalizedText::of(Phrase::UNABLETOFIND) + name);
}

void ClientProt::sendWindowDetails(Client& client) {
    client.protocol.outboundBuffer.p1isaac(WINDOW_STATUS);
    client.protocol.outboundBuffer.p1(client.displayMode.getWindowMode());
    client.protocol.outboundBuffer.p2(client.canvasWidth);
    client.protocol.outboundBuffer.p2(client.canvasHeight);
    client.protocol.outboundBuffer.p1(client.preferences.antiAliasingMode);
}

void ClientProt::ping(Client& client, bool force) {
    if (client.state != Client::PLAYING && client.state != Client::LOADING_MAP) {
        return;
    }
    client.protocol.ticksSinceWrite++;
    if (client.protocol.ticksSinceWrite < 50 && !force) {
        return;
    }
    client.protocol.ticksSinceWrite = 0;
    if (!client.login.pingFailed && client.protocol.socket != nullptr) {
        client.protocol.outboundBuffer.p1isaac(NO_TIMEOUT);
        try {
            client.protocol.socket->write(client.protocol.outboundBuffer.data.data(), client.protocol.outboundBuffer.offset);
            client.protocol.outboundBuffer.offset = 0;
        } catch (const IoError&) {
            client.login.pingFailed = true;
        }
    }
}

} // namespace rt4
