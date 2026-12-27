#include "ui/Chat.h"

#include "client/Client.h"
#include <algorithm>

#include "config/QuickChatPhraseType.h"
#include "net/LoginManager.h"
#include "ui/IgnoreList.h"
#include "ui/InterfaceList.h"

namespace rt4 {

namespace {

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
    transmitAt = client_.interfaces.transmitTimer;
}

void Chat::add(const Text& name, int type, const Text& message) { add(-1, type, message, nullptr, name); }

struct Chat::Hidden {
    int64_t numbers[100] = {};
    int nextNumber = 0;
};

namespace {

typedef Chat::Hidden Hidden;

} // namespace

Chat::Chat(Client& client) : client_(client), hidden(new Hidden()) {}
Chat::~Chat() = default;

bool Chat::isRepeated(int64_t number) { Hidden& my = *hidden; return std::find(std::begin(my.numbers), std::end(my.numbers), number) != std::end(my.numbers); }

void Chat::remember(int64_t number) {
    Hidden& my = *hidden;
    my.numbers[my.nextNumber] = number;
    my.nextNumber = (my.nextNumber + 1) % 100;
}

bool Chat::isHidden(int64_t key, int rank, bool isQuickChat) {
    if (rank > 1) return false;
    const bool mayOnlyQuickChat = (client_.login.playerUnderage && !client_.login.parentalChatConsent) || client_.login.mapQuickChat;
    return (!isQuickChat && mayOnlyQuickChat) || client_.ignoreList.contains(key);
}

Text Chat::crownOf(int rank) { return rank == 2 || rank == 3 ? "<img=1>" : rank == 1 ? "<img=0>" : ""; }

} // namespace rt4
