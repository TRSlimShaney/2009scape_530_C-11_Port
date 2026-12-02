// rt4/ClientProt.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ClientProt.h"

#include "rt4/Buffer.h"
#include "rt4/BufferedSocket.h"
#include "rt4/Camera.h"
#include "rt4/Chat.h"
#include "rt4/Component.h"
#include "rt4/ComponentPointer.h"
#include "rt4/Cs1ScriptRunner.h"
#include "rt4/DisplayMode.h"
#include "rt4/GameShell.h"
#include "rt4/HashTable.h"
#include "rt4/HookRequest.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/Keyboard.h"
#include "rt4/LocalizedText.h"
#include "rt4/LoginManager.h"
#include "rt4/MiniMenu.h"
#include "rt4/Node.h"
#include "rt4/Packet.h"
#include "rt4/PathFinder.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/Preferences.h"
#include "rt4/Protocol.h"
#include "rt4/ScriptRunner.h"
#include "rt4/ServerActiveProperties.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ClientProt ------------------------------------------------------------

constexpr jint ClientProt::CLIENT_CHEAT;
constexpr jint ClientProt::CLAN_JOINCHAT_LEAVECHAT;
constexpr jint ClientProt::CLAN_KICKUSER;
constexpr jint ClientProt::FRIENDLIST_ADD;
constexpr jint ClientProt::FRIENDLIST_DEL;
constexpr jint ClientProt::FRIEND_SETRANK;
constexpr jint ClientProt::IGNORELIST_ADD;
constexpr jint ClientProt::IGNORELIST_DEL;
constexpr jint ClientProt::WINDOW_STATUS;
constexpr jint ClientProt::TRANSMITVAR_VERIFYID;
constexpr jint ClientProt::EVENT_MOUSE_MOVE;
constexpr jint ClientProt::EVENT_MOUSE_CLICK;
constexpr jint ClientProt::EVENT_CAMERA_POSITION;
constexpr jint ClientProt::EVENT_APPLET_FOCUS;
constexpr jint ClientProt::RESUME_P_COUNTDIALOG;
constexpr jint ClientProt::RESUME_P_NAMEDIALOG;
constexpr jint ClientProt::RESUME_P_STRINGDIALOG;
constexpr jint ClientProt::SET_CHATFILTERSETTINGS;
constexpr jint ClientProt::BUG_REPORT;
constexpr jint ClientProt::SOUND_SONGEND;
constexpr jint ClientProt::MOVE_GAMECLICK;
constexpr jint ClientProt::MOVE_MINIMAPCLICK;
constexpr jint ClientProt::CLOSE_MODAL;
constexpr jint ClientProt::NO_TIMEOUT;

ClientProt::ClientProt() {
}

ClientProt::~ClientProt() {
}

// client!vg.a (Lclient!na;IIBI)V
void ClientProt::sendButtonClick(jvm::Ref<JagString> opBase, jint childId, jint op, jint componentId) {
    jvm::Ref<Component> component = InterfaceList::getComponent(componentId, childId);
    if (component == nullptr) {
        return;
    }
    if (component->onOptionClick != nullptr) {
        jvm::Ref<HookRequest> hookRequest = jvm::jnew<HookRequest>();
        hookRequest->arguments = component->onOptionClick;
        hookRequest->source = component;
        hookRequest->opBase = opBase;
        hookRequest->op = op;
        ScriptRunner::run(hookRequest);
    }
    jboolean sendToServer = true;
    if (component->clientCode > 0) {
        sendToServer = MiniMenu::handleSpecialButtonAction(component);
    }
    if (!sendToServer || !InterfaceList::getServerActiveProperties(component)->isButtonEnabled(op - 1)) {
        return;
    }
    if (op == 1) {
        Protocol::outboundBuffer->p1isaac(155);
        Protocol::outboundBuffer->p4(componentId);
        Protocol::outboundBuffer->p2(childId);
    }
    if (op == 2) {
        Protocol::outboundBuffer->p1isaac(196);
        Protocol::outboundBuffer->p4(componentId);
        Protocol::outboundBuffer->p2(childId);
    }
    if (op == 3) {
        Protocol::outboundBuffer->p1isaac(124);
        Protocol::outboundBuffer->p4(componentId);
        Protocol::outboundBuffer->p2(childId);
    }
    if (op == 4) {
        Protocol::outboundBuffer->p1isaac(199);
        Protocol::outboundBuffer->p4(componentId);
        Protocol::outboundBuffer->p2(childId);
    }
    if (op == 5) {
        Protocol::outboundBuffer->p1isaac(234);
        Protocol::outboundBuffer->p4(componentId);
        Protocol::outboundBuffer->p2(childId);
    }
    if (op == 6) {
        Protocol::outboundBuffer->p1isaac(168);
        Protocol::outboundBuffer->p4(componentId);
        Protocol::outboundBuffer->p2(childId);
    }
    if (op == 7) {
        Protocol::outboundBuffer->p1isaac(166);
        Protocol::outboundBuffer->p4(componentId);
        Protocol::outboundBuffer->p2(childId);
    }
    if (op == 8) {
        Protocol::outboundBuffer->p1isaac(64);
        Protocol::outboundBuffer->p4(componentId);
        Protocol::outboundBuffer->p2(childId);
    }
    if (op == 9) {
        Protocol::outboundBuffer->p1isaac(53);
        Protocol::outboundBuffer->p4(componentId);
        Protocol::outboundBuffer->p2(childId);
    }
    if (op == 10) {
        Protocol::outboundBuffer->p1isaac(9);
        Protocol::outboundBuffer->p4(componentId);
        Protocol::outboundBuffer->p2(childId);
    }
}

// client!pi.c (III)V
void ClientProt::sendMovePacket(jint pathLength, jint moveType) {
    jint clampedLength = pathLength;
    if (pathLength > 25) {
        clampedLength = 25;
    }
    pathLength--;
    jint startX = PathFinder::queueX[pathLength];
    jint startY = PathFinder::queueY[pathLength];
    if (moveType == 0) {
        Protocol::outboundBuffer->p1isaac(ClientProt::MOVE_GAMECLICK);
        Protocol::outboundBuffer->p1(clampedLength + clampedLength + 3);
    }
    if (moveType == 1) {
        Protocol::outboundBuffer->p1isaac(ClientProt::MOVE_MINIMAPCLICK);
        Protocol::outboundBuffer->p1(clampedLength + clampedLength + 3 + 14);
    }
    if (moveType == 2) {
        Protocol::outboundBuffer->p1isaac(77);
        Protocol::outboundBuffer->p1(clampedLength + clampedLength + 3);
    }
    Protocol::outboundBuffer->p1add(Keyboard::pressedKeys[Keyboard::KEY_CTRL] ? 1 : 0);
    Protocol::outboundBuffer->p2(Camera::originX + startX);
    Protocol::outboundBuffer->p2add(Camera::originY + startY);
    LoginManager::mapFlagY = PathFinder::queueY[0];
    LoginManager::mapFlagX = PathFinder::queueX[0];
    for (jint i = 1; i < clampedLength; i++) {
        pathLength--;
        Protocol::outboundBuffer->p1add(PathFinder::queueX[pathLength] - startX);
        Protocol::outboundBuffer->p1sub(PathFinder::queueY[pathLength] - startY);
    }
}

// client!mc.f (B)V
void ClientProt::closeWidget() {
    Protocol::outboundBuffer->p1isaac(ClientProt::CLOSE_MODAL);
    for (jvm::Ref<ComponentPointer> pointer = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->head()); pointer != nullptr; pointer = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->next())) {
        if (pointer->type == 0) {
            InterfaceList::closeInterface(true, pointer);
        }
    }
    if (Cs1ScriptRunner::pleaseWaitComponent != nullptr) {
        InterfaceList::redraw(Cs1ScriptRunner::pleaseWaitComponent);
        Cs1ScriptRunner::pleaseWaitComponent = nullptr;
    }
}

// client!wh.a (IILclient!na;)V
void ClientProt::clickPlayerOption(jint option, jvm::Ref<JagString> playerName) {
    jvm::Ref<JagString> formattedName = playerName->toBase37Name()->toTitleCase();
    jboolean found = false;
    for (jint i = 0; i < PlayerList::size; i++) {
        jvm::Ref<Player> player = PlayerList::players[PlayerList::ids[i]];
        if (player != nullptr && player->username != nullptr && player->username->equalsIgnoreCase(formattedName)) {
            found = true;
            PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 1, false, 0, player->movementQueueX[0], 1, 0, 2, player->movementQueueY[0], PlayerList::self->movementQueueX[0]);
            if (option == 1) {
                Protocol::outboundBuffer->p1isaac(68);
                Protocol::outboundBuffer->ip2add(PlayerList::ids[i]);
            } else if (option == 4) {
                Protocol::outboundBuffer->p1isaac(180);
                Protocol::outboundBuffer->ip2add(PlayerList::ids[i]);
            } else if (option == 5) {
                Protocol::outboundBuffer->p1isaac(4);
                Protocol::outboundBuffer->ip2(PlayerList::ids[i]);
            } else if (option == 6) {
                Protocol::outboundBuffer->p1isaac(133);
                Protocol::outboundBuffer->ip2(PlayerList::ids[i]);
            } else if (option == 7) {
                Protocol::outboundBuffer->p1isaac(114);
                Protocol::outboundBuffer->ip2add(PlayerList::ids[i]);
            }
            break;
        }
    }
    if (!found) {
        Chat::add(JagString::EMPTY, 0, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::UNABLETOFIND, formattedName}));
    }
}

// client!ej.i (I)V
void ClientProt::sendWindowDetails() {
    Protocol::outboundBuffer->p1isaac(ClientProt::WINDOW_STATUS);
    Protocol::outboundBuffer->p1(DisplayMode::getWindowMode());
    Protocol::outboundBuffer->p2(GameShell::canvasWidth);
    Protocol::outboundBuffer->p2(GameShell::canvasHeight);
    Protocol::outboundBuffer->p1(Preferences::antiAliasingMode);
}

// client!ah.a (BZ)V
void ClientProt::ping(jboolean force) {
    client::audioLoop();
    if (client::gameState != 30 && client::gameState != 25) {
        return;
    }
    Protocol::ticksSinceWrite++;
    if (Protocol::ticksSinceWrite < 50 && !force) {
        return;
    }
    Protocol::ticksSinceWrite = 0;
    if (!LoginManager::pingFailed && Protocol::socket != nullptr) {
        Protocol::outboundBuffer->p1isaac(ClientProt::NO_TIMEOUT);
        try {
            Protocol::socket->write(Protocol::outboundBuffer->data, Protocol::outboundBuffer->offset);
            Protocol::outboundBuffer->offset = 0;
        } catch (const jvm::IOException&) {
            LoginManager::pingFailed = true;
        }
    }
    client::audioLoop();
}


} // namespace rt4
