#include "ui/CameraKeys.h"

#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "config/VarcDomain.h"
#include "core/PortFile.h"
#include "ui/Component.h"
#include "ui/InterfaceInput.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/Mouse.h"
#include "ui/WorldMap.h"

namespace rt4 {

namespace {

const char* const FILE_NAME = "keyboard.txt";
const std::string LETTERS = "camera=wasd";
// The scripts' variables: the message that is typed, and what the game asks for instead (0 or less for nothing)
const int MESSAGE = 1, ASKED = 5;
const int ESCAPE = 13;
const int CHAT = 137, QUICK_CHAT = 0;  // the interface, and the component of it that is shown while Quick Chat is
const int CHAT_LINE = CHAT << 16 | 51;

} // namespace

void CameraKeys::read() { hasLetters_ = !ConsoleProfile::isOn() && PortFile::read(FILE_NAME).compare(0, LETTERS.size(), LETTERS) == 0; }

void CameraKeys::useLetters(bool letters) {
    hasLetters_ = letters;
    isTyping_ = false;
    PortFile::write(FILE_NAME, (letters ? LETTERS : "camera=arrows") + "\n");
}

bool CameraKeys::isAsked() const {
    const Array<Ref<Component>>& chat = client_.interfaces.components[CHAT];
    const bool isQuickChat = chat != nullptr && chat[QUICK_CHAT] != nullptr && !chat[QUICK_CHAT]->hidden;
    return isQuickChat || client_.varcs.varcs[ASKED] > 0 || client_.worldMap.component != nullptr;
}

void CameraKeys::begin() { isLineClicked_ = doOthersWait_ = false; }

void CameraKeys::waits(const Component& component, bool isClicked) {
    if (!hasLetters_ && !wasClosed_) return;
    if (component.id != CHAT_LINE) {
        doOthersWait_ = true;
        return;
    }
    if (isClicked) isLineClicked_ = isTyping_ = true;
    if (isChatClosed() == wasClosed_) return;
    wasClosed_ = !wasClosed_;
    client_.interfaces.redraw(component);
}

void CameraKeys::loop() {
    for (const InterfaceInput::Key& key : client_.interfaceInput.typed) if (key.code == Keyboard::KEY_ENTER || key.code == ESCAPE) isTyping_ = false;
    if (client_.mouse.clickButton != 0 && !isLineClicked_) isTyping_ = false;
    client_.keyboard.lettersTurn = isChatClosed() && !doOthersWait_;
}

bool CameraKeys::isKept(const Component& component, int code, int character) const {
    return component.id == CHAT_LINE && isChatClosed() && (character >= ' ' || character == '\b' || code == Keyboard::KEY_BACK_SPACE);
}

Text CameraKeys::shown(const Component& component, const Text& text) const {
    if (component.id != CHAT_LINE || !isChatClosed() || !text.endsWith("*")) return text;
    const Text& message = client_.varcs.varcstrs[MESSAGE];
    const bool isEmpty = message.isMissing() || message.length() == 0;
    return text.substring(0, text.length() - 1) + (isEmpty ? "Click here to chat" : "");
}

} // namespace rt4
