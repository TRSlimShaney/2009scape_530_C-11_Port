#ifndef RT4_CLIENTPROT_H
#define RT4_CLIENTPROT_H

#include "core/Text.h"
#include "world/PathFinder.h"

namespace rt4 {

class Client;
class Component;

class ClientProt {
public:
    enum Opcode {
        CLIENT_CHEAT = 44,
        CLAN_JOINCHAT_LEAVECHAT = 104,
        CLAN_KICKUSER = 162,
        FRIENDLIST_ADD = 120,
        FRIENDLIST_DEL = 57,
        FRIEND_SETRANK = 188,
        IGNORELIST_ADD = 34,
        IGNORELIST_DEL = 213,
        WINDOW_STATUS = 243,
        TRANSMITVAR_VERIFYID = 177,
        EVENT_MOUSE_MOVE = 123,
        EVENT_MOUSE_CLICK = 75,
        EVENT_CAMERA_POSITION = 21,
        EVENT_APPLET_FOCUS = 22,
        RESUME_P_COUNTDIALOG = 23,
        RESUME_P_NAMEDIALOG = 244,
        RESUME_P_STRINGDIALOG = 65,
        SET_CHATFILTERSETTINGS = 157,
        BUG_REPORT = 99,
        MESSAGE_PUBLIC = 237,
        MESSAGE_PRIVATE = 201,
        MESSAGE_QUICKCHAT_PUBLIC = 167,
        MESSAGE_QUICKCHAT_PRIVATE = 178,
        SOUND_SONGEND = 137,
        MOVE_GAMECLICK = 215,
        MOVE_MINIMAPCLICK = 39,
        CLOSE_MODAL = 184,
        NO_TIMEOUT = 93,
        MOVE_TO_TARGET = 77,
        PREFERENCES = 98,
        USE_ON_TILE = 131,
        CHOOSE_TILE = 179,
        MOVE_ITEM = 231,
        DROP_COMPONENT = 79,
        IDLE = 245,
    };

    static bool isForServer(Client& client, const Component& button);  // and not something the client does itself
    static void sendPlainClick(Client& client, const Component& button);  // not in the original: the first option of any kind of button
    static void sendButtonClick(Client& client, const Text& opBase, int childId, int op, int componentId);
    static void sendMovePacket(Client& client, PathFinder::Reason reason);  // of PathFinder's path
    static void closeWidget(Client& client);
    static void clickPlayerOption(Client& client, int option, const Text& playerName);
    static void sendWindowDetails(Client& client);
    static void ping(Client& client, bool force);
};

} // namespace rt4

#endif
