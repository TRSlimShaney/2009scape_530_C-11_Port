#ifndef RT4_CHAT_H
#define RT4_CHAT_H

#include <memory>
#include <cstdint>

#include "core/Array.h"
#include "core/Object.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Client;
class QuickChatPhraseType;

class Chat {
    Client& client_;

public:
    explicit Chat(Client& client);
    ~Chat();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Chat.cpp knows

    static const int MAX_SIZE = 100;

    // The last 100 messages, the newest first
    UniqueArray<int> types = UniqueArray<int>(MAX_SIZE);
    UniqueArray<Text> clans = UniqueArray<Text>(MAX_SIZE);
    UniqueArray<Text> messages = UniqueArray<Text>(MAX_SIZE);
    UniqueArray<int> phraseIds = UniqueArray<int>(MAX_SIZE);  // of a quick chat message, or -1
    UniqueArray<Text> names = UniqueArray<Text>(MAX_SIZE);
    int size = 0;  // of all there ever were
    int transmitAt = 0;
    int publicFilter = 0, privateFilter = 0, tradeFilter = 0;

    // The quick chat phrase that the user puts together
    struct Phrase {
        int id = 0;
        Ref<QuickChatPhraseType> type;
        UniqueArray<int> values;
    };
    Phrase phrase;

    void add(int phraseId, int type, const Text& message, const Text& clan, const Text& name);
    void add(const Text& name, int type, const Text& message);

    // Messages from others have numbers, to know those that come again.
    bool isRepeated(int64_t number);
    void remember(int64_t number);

    // Of a sender. Rank: 1 for a player moderator, 2 or 3 for one of Jagex
    bool isHidden(int64_t key, int rank, bool isQuickChat);  // the user doesn't want or may not read it
    static Text crownOf(int rank);
};

} // namespace rt4

#endif
