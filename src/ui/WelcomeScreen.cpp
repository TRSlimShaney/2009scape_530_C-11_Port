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
    if (interfaceId != ID || !ConsoleProfile::isOn()) return false;
    client_.interfaces.checkId(ID);
    if (!client_.interfaces.load(ID)) return false;
    const Ref<Component> button = client_.interfaces.getComponent(ID << 16 | PLAY);
    if (button == nullptr) return false;
    ClientProt::sendPlainClick(client_, *button);
    isWaiting_ = true;
    since_ = MonotonicClock::currentTimeMillis();
    parentId_ = parentId;
    type_ = type;
    return true;
}

void WelcomeScreen::update() {
    if (!isWaiting_ || MonotonicClock::currentTimeMillis() - since_ < PATIENCE || client_.state != Client::PLAYING) return;
    isWaiting_ = false;
    client_.interfaces.open(ID, parentId_, type_);
}

} // namespace rt4
