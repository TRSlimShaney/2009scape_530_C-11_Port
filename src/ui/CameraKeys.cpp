#include "ui/CameraKeys.h"

#include <algorithm>
#include <vector>

#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "config/VarcDomain.h"
#include "core/PortFile.h"
#include "ui/Component.h"
#include "ui/InterfaceInput.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/WorldMap.h"

namespace rt4 {

namespace {

const char* const FILE_NAME = "keyboard.txt";
const std::string LETTERS = "camera=wasd";
// The scripts' variables: the message that is typed, and what the game asks for instead (0 or less for nothing)
const int MESSAGE = 1, ASKED = 5;
const int ESCAPE = 13;
const int CHAT = 137, QUICK_CHAT = 0;  // the interface, and the component of it that is shown while Quick Chat is

} // namespace

void CameraKeys::read() { hasLetters_ = !ConsoleProfile::isOn() && PortFile::read(FILE_NAME).compare(0, LETTERS.size(), LETTERS) == 0; }

void CameraKeys::useLetters(bool letters) {
    hasLetters_ = letters;
    isBegun_ = false;
    PortFile::write(FILE_NAME, (letters ? LETTERS : "camera=arrows") + "\n");
}

bool CameraKeys::isAsked() const {
    const Array<Ref<Component>>& chat = client_.interfaces.components[CHAT];
    const bool isQuickChat = chat != nullptr && chat[QUICK_CHAT] != nullptr && !chat[QUICK_CHAT]->hidden;
    return isQuickChat || client_.varcs.varcs[ASKED] > 0 || client_.worldMap.component != nullptr;
}

void CameraKeys::begin() {
    if (!hasLetters_) return;
    std::vector<InterfaceInput::Key>& typed = client_.interfaceInput.typed;
    const auto isEnter = [](const InterfaceInput::Key& key) { return key.code == Keyboard::KEY_ENTER; };
    const bool begins = !wasTyping_ && std::any_of(typed.begin(), typed.end(), isEnter);
    if (begins) typed.erase(std::remove_if(typed.begin(), typed.end(), isEnter), typed.end());
    else for (const InterfaceInput::Key& key : typed) if (isEnter(key) || key.code == ESCAPE) isBegun_ = false;
    if (begins || hasBegun_) {  // it comes as a letter, too, which may be a cycle later
        typed.erase(std::remove_if(typed.begin(), typed.end(), [](const InterfaceInput::Key& key) { return key.code == -1 && (key.character == '\n' || key.character == '\r'); }), typed.end());
    }
    if (begins) isBegun_ = true;
    hasBegun_ = begins;
}

void CameraKeys::loop() {
    const Text& message = client_.varcs.varcstrs[MESSAGE];
    const bool isTyping = isBegun_ || isAsked() || (!message.isMissing() && message.length() > 0);
    wasTyping_ = isTyping;
    client_.keyboard.lettersTurn = hasLetters_ && !isTyping;
}

} // namespace rt4
