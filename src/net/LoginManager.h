#ifndef RT4_LOGINMANAGER_H
#define RT4_LOGINMANAGER_H

#include "core/Text.h"

namespace rt4 {

// Logs the user in and out.
class LoginManager {
public:
    static int step;     // 0: no login is going on
    static int hopStep;  // the same for asking a server which world to log in to
    static int loops, hopLoops;    // cycles since it began or was tried again
    static int errors, hopErrors;  // how often it was tried again
    static int reply;  // of the server; -2: no login, -3: none yet, -4: no connection, -5: it took too long, 3: no name or password
    static int disallowResult;  // why, after some
    static int hopTime;         // cycles to wait before the user may enter another world

    // What the server says about the user
    static int staffModLevel, blackmarks;
    static bool playerUnderage, playerMember, parentalChatConsent, parentalAdvertConsent;
    static bool mapMembers, mapQuickChat;  // and about the world

    static bool pingFailed;
    static int loginType;
    static int ticksSinceLastPacket;
    static int loginScreenId;

    static void startLogin(const Text& username, const Text& password, int type);
    static void clear();     // begins to log in
    static void loopAuto();  // every cycle: hopStep, and step
    static void loop();
    static void continueDelayedLogin();
    static void processLogout();
    static void reconnect();  // the game goes on after a lost connection
};

} // namespace rt4

#endif
