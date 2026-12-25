#ifndef RT4_CHAT_H
#define RT4_CHAT_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class Chat {
public:
    static JArray<int> types;
    static JArray<Text> clans;
    static JArray<Text> messages;
    static JArray<int> phraseIds;
    static JArray<Text> names;
    static JArray<int64_t> recentMessages;
    static int transmitAt;
    static int size;
    static int tradeFilter;
    static int privateFilter;
    static int publicFilter;
    static int messageCounter;

    static void add(int phraseId, int type, Text message, Text clan, Text name);
    static void add(Text name, int type, Text message);
    static void addClanChannelMessage(Text message, Text name, Text clan);

    static void clinit();
};

} // namespace rt4

#endif
