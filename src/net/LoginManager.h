#ifndef RT4_LOGINMANAGER_H
#define RT4_LOGINMANAGER_H

#include "core/Text.h"

namespace rt4 {

class Client;

// Logs the user in and out.
class LoginManager {
    Client& client_;


public:
    explicit LoginManager(Client& client) : client_(client) {}

    int step = 0;     // 0: no login is going on
    int hopStep = 0;  // the same for asking a server which world to log in to
    int loops = 0, hopLoops = 0;    // cycles since it began or was tried again
    int errors = 0, hopErrors = 0;  // how often it was tried again
    int reply = -2;  // of the server; -2: no login, -3: none yet, -4: no connection, -5: it took too long, 3: no name or password
    int disallowResult = -1;  // why, after some
    int hopTime = 0;         // cycles to wait before the user may enter another world

    // What the server says about the user
    int staffModLevel = 0, blackmarks = 0;
    bool playerUnderage = false, playerMember = false, parentalChatConsent = false, parentalAdvertConsent = false;
    bool mapMembers = false, mapQuickChat = false;  // and about the world

    bool pingFailed = false;
    int loginType = -1;
    int ticksSinceLastPacket = 0;
    int loginScreenId = 0;

    void startLogin(const Text& username, const Text& password, int type);
    void clear();     // begins to log in
    void loopAuto();  // every cycle: hopStep, and step
    void loop();
    void continueDelayedLogin();
    void processLogout();
    void reconnect();  // the game goes on after a lost connection
};

} // namespace rt4

#endif
