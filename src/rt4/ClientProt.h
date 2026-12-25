#ifndef RT4_CLIENTPROT_H
#define RT4_CLIENTPROT_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class ClientProt : public jvm::JObject {
public:
    static constexpr int CLIENT_CHEAT = 44;
    static constexpr int CLAN_JOINCHAT_LEAVECHAT = 104;
    static constexpr int CLAN_KICKUSER = 162;
    static constexpr int FRIENDLIST_ADD = 120;
    static constexpr int FRIENDLIST_DEL = 57;
    static constexpr int FRIEND_SETRANK = 188;
    static constexpr int IGNORELIST_ADD = 34;
    static constexpr int IGNORELIST_DEL = 213;
    static constexpr int WINDOW_STATUS = 243;
    static constexpr int TRANSMITVAR_VERIFYID = 177;
    static constexpr int EVENT_MOUSE_MOVE = 123;
    static constexpr int EVENT_MOUSE_CLICK = 75;
    static constexpr int EVENT_CAMERA_POSITION = 21;
    static constexpr int EVENT_APPLET_FOCUS = 22;
    static constexpr int RESUME_P_COUNTDIALOG = 23;
    static constexpr int RESUME_P_NAMEDIALOG = 244;
    static constexpr int RESUME_P_STRINGDIALOG = 65;
    static constexpr int SET_CHATFILTERSETTINGS = 157;
    static constexpr int BUG_REPORT = 99;
    static constexpr int SOUND_SONGEND = 137;
    static constexpr int MOVE_GAMECLICK = 215;
    static constexpr int MOVE_MINIMAPCLICK = 39;
    static constexpr int CLOSE_MODAL = 184;
    static constexpr int NO_TIMEOUT = 93;

    ClientProt();
    virtual ~ClientProt();

    static void sendButtonClick(jvm::Ref<JagString> opBase, int childId, int op, int componentId);
    static void sendMovePacket(int pathLength, int moveType);
    static void closeWidget();
    static void clickPlayerOption(int option, jvm::Ref<JagString> playerName);
    static void sendWindowDetails();
    static void ping(bool force);
};

} // namespace rt4

#endif
