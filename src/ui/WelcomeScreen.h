// Not in the original: on a console the game starts right after the login. The screen that the server opens first, with the
// news and a button to play, isn't shown: its button is pressed at once.
#ifndef RT4_WELCOMESCREEN_H
#define RT4_WELCOMESCREEN_H

#include <cstdint>

namespace rt4 {

class Client;

class WelcomeScreen {
    Client& client_;

public:
    explicit WelcomeScreen(Client& client) : client_(client) {}

    bool skips(int interfaceId, int parentId, int type);  // true if it isn't to be opened
    void topOpened() { isWaiting_ = false; }               // the server went on
    void update();  // each cycle: shows it after all if the server doesn't answer

private:
    static const int ID = 378, PLAY = 140;
    static const int PATIENCE = 5000;  // milliseconds

    bool isWaiting_ = false;
    int64_t since_ = 0;
    int parentId_ = -1, type_ = 0;
};

} // namespace rt4

#endif
