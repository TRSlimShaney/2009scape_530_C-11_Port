#include "ui/Chat.h"

#include "core/Text.h"
#include "ui/InterfaceList.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<int> Chat::types = JArray<int>(100);
JArray<Text> Chat::clans = JArray<Text>(100);
JArray<Text> Chat::messages = JArray<Text>(100);
JArray<int> Chat::phraseIds = JArray<int>(100);
JArray<Text> Chat::names = JArray<Text>(100);
JArray<int64_t> Chat::recentMessages = JArray<int64_t>(100);
int Chat::transmitAt = 0;
int Chat::size = 0;
int Chat::tradeFilter = 0;
int Chat::privateFilter = 0;
int Chat::publicFilter = 0;
int Chat::messageCounter = 0;

void Chat::add(int phraseId, int type, Text message, Text clan, Text name) {
    for (int i = 99; i > 0; i--) {
        types[i] = types[i - 1];
        names[i] = names[i - 1];
        messages[i] = messages[i - 1];
        clans[i] = clans[i - 1];
        phraseIds[i] = phraseIds[i - 1];
    }
    size++;
    types[0] = type;
    names[0] = name;
    transmitAt = InterfaceList::transmitTimer;
    phraseIds[0] = phraseId;
    messages[0] = message;
    clans[0] = clan;
}

void Chat::add(Text name, int type, Text message) {
    add(-1, type, message, nullptr, name);
}

void Chat::addClanChannelMessage(Text message, Text name, Text clan) {
    add(-1, 9, message, clan, name);
}

} // namespace rt4
