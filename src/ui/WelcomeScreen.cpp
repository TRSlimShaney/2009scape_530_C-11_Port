#include "ui/WelcomeScreen.h"

#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "core/MonotonicClock.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/Component.h"
#include "ui/InterfaceList.h"

namespace rt4 {

bool WelcomeScreen::skips(int interfaceId, int parentId, int type) {
    if (isWaiting_ && interfaceId != ID && parentId >> 16 == parts_[0].parentId >> 16) {
        parts_.push_back({interfaceId, parentId, type});
        return true;
    }
    if (interfaceId != ID || !ConsoleProfile::isOn()) return false;
    client_.interfaces.checkId(ID);
    if (!client_.interfaces.load(ID)) return false;
    const Ref<Component> button = client_.interfaces.getComponent(ID << 16 | PLAY);
    if (button == nullptr) return false;
    ClientProt::sendPlainClick(client_, *button);
    isWaiting_ = true;
    since_ = MonotonicClock::currentTimeMillis();
    parts_.assign(1, {interfaceId, parentId, type});
    return true;
}

void WelcomeScreen::topOpened() {
    if (isWaiting_) client_.fullRedraw = true;
    isWaiting_ = false;
}

bool WelcomeScreen::keepsPicture() const {
    return ConsoleProfile::isOn() && client_.state == Client::PLAYING && (isWaiting_ || client_.interfaces.topLevelInterface == -1);
}

void WelcomeScreen::update() {
    if (client_.state == Client::TITLE) isWaiting_ = false;  // the connection was lost
    if (!isWaiting_ || MonotonicClock::currentTimeMillis() - since_ < PATIENCE || client_.state != Client::PLAYING) return;
    isWaiting_ = false;
    client_.fullRedraw = true;
    for (const Part& part : parts_) client_.interfaces.open(part.interfaceId, part.parentId, part.type);
}

} // namespace rt4
