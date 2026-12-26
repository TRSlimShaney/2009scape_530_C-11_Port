#ifndef RT4_CHAT_H
#define RT4_CHAT_H

#include <cstdint>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Chat {
public:
    // The last 100 messages, the newest first
    static UniqueArray<int> types;
    static UniqueArray<Text> clans;
    static UniqueArray<Text> messages;
    static UniqueArray<int> phraseIds;  // of a quick chat message, or -1
    static UniqueArray<Text> names;
    static int size;  // of all there ever were
    static int transmitAt;
    static int publicFilter, privateFilter, tradeFilter;

    static void add(int phraseId, int type, const Text& message, const Text& clan, const Text& name);
    static void add(const Text& name, int type, const Text& message);

    // Messages from others have numbers, to know those that come again.
    static bool isRepeated(int64_t number);
    static void remember(int64_t number);

    // Of a sender. Rank: 1 for a player moderator, 2 or 3 for one of Jagex
    static bool isHidden(int64_t key, int rank, bool isQuickChat);  // the user doesn't want or may not read it
    static Text crownOf(int rank);
};

} // namespace rt4

#endif
