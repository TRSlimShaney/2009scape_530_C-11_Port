#include "ui/Chat.h"

#include "client/Client.h"
#include <algorithm>

#include "net/LoginManager.h"
#include "ui/IgnoreList.h"
#include "ui/InterfaceList.h"

namespace rt4 {

namespace {


int64_t s_numbers[100] = {};
int s_nextNumber = 0;

template <typename T>
void push(UniqueArray<T>& values, const T& value) {
    std::copy_backward(values.begin(), values.end() - 1, values.end());
    values[0] = value;
}

} // namespace


void Chat::add(int phraseId, int type, const Text& message, const Text& clan, const Text& name) {
    push(types, type);
    push(names, name);
    push(messages, message);
    push(clans, clan);
    push(phraseIds, phraseId);
    size++;
    transmitAt = theClient().interfaces.transmitTimer;
}

void Chat::add(const Text& name, int type, const Text& message) { add(-1, type, message, nullptr, name); }

bool Chat::isRepeated(int64_t number) { return std::find(std::begin(s_numbers), std::end(s_numbers), number) != std::end(s_numbers); }

void Chat::remember(int64_t number) {
    s_numbers[s_nextNumber] = number;
    s_nextNumber = (s_nextNumber + 1) % 100;
}

bool Chat::isHidden(int64_t key, int rank, bool isQuickChat) {
    if (rank > 1) return false;
    const bool mayOnlyQuickChat = (theClient().login.playerUnderage && !theClient().login.parentalChatConsent) || theClient().login.mapQuickChat;
    return (!isQuickChat && mayOnlyQuickChat) || theClient().ignoreList.contains(key);
}

Text Chat::crownOf(int rank) { return rank == 2 || rank == 3 ? "<img=1>" : rank == 1 ? "<img=0>" : ""; }

} // namespace rt4
