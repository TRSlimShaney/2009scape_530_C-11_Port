#include "ui/Chat.h"

#include <algorithm>

#include "net/LoginManager.h"
#include "ui/IgnoreList.h"
#include "ui/InterfaceList.h"

namespace rt4 {

namespace {

const int MAX_SIZE = 100;

int64_t s_numbers[100] = {};
int s_nextNumber = 0;

template <typename T>
void push(UniqueArray<T>& values, const T& value) {
    std::copy_backward(values.begin(), values.end() - 1, values.end());
    values[0] = value;
}

} // namespace

UniqueArray<int> Chat::types = UniqueArray<int>(MAX_SIZE);
UniqueArray<Text> Chat::clans = UniqueArray<Text>(MAX_SIZE);
UniqueArray<Text> Chat::messages = UniqueArray<Text>(MAX_SIZE);
UniqueArray<int> Chat::phraseIds = UniqueArray<int>(MAX_SIZE);
UniqueArray<Text> Chat::names = UniqueArray<Text>(MAX_SIZE);
int Chat::size = 0;
int Chat::transmitAt = 0;
int Chat::publicFilter = 0;
int Chat::privateFilter = 0;
int Chat::tradeFilter = 0;

void Chat::add(int phraseId, int type, const Text& message, const Text& clan, const Text& name) {
    push(types, type);
    push(names, name);
    push(messages, message);
    push(clans, clan);
    push(phraseIds, phraseId);
    size++;
    transmitAt = InterfaceList::transmitTimer;
}

void Chat::add(const Text& name, int type, const Text& message) { add(-1, type, message, nullptr, name); }

bool Chat::isRepeated(int64_t number) { return std::find(std::begin(s_numbers), std::end(s_numbers), number) != std::end(s_numbers); }

void Chat::remember(int64_t number) {
    s_numbers[s_nextNumber] = number;
    s_nextNumber = (s_nextNumber + 1) % 100;
}

bool Chat::isHidden(int64_t key, int rank, bool isQuickChat) {
    if (rank > 1) return false;
    const bool mayOnlyQuickChat = (LoginManager::playerUnderage && !LoginManager::parentalChatConsent) || LoginManager::mapQuickChat;
    return (!isQuickChat && mayOnlyQuickChat) || IgnoreList::contains(key);
}

Text Chat::crownOf(int rank) { return rank == 2 || rank == 3 ? "<img=1>" : rank == 1 ? "<img=0>" : ""; }

} // namespace rt4
