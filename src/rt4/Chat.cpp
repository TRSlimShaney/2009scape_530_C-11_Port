#include "rt4/Chat.h"

#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

JArray<int> Chat::types;
JArray<Ref<JagString>> Chat::clans;
JArray<Ref<JagString>> Chat::messages;
JArray<int> Chat::phraseIds;
JArray<Ref<JagString>> Chat::names;
JArray<int64_t> Chat::recentMessages;
int Chat::transmitAt = 0;
int Chat::size = 0;
int Chat::tradeFilter = 0;
int Chat::privateFilter = 0;
int Chat::publicFilter = 0;
int Chat::messageCounter = 0;

Chat::Chat() {
}

Chat::~Chat() {
}

void Chat::add(int phraseId, int type, Ref<JagString> message, Ref<JagString> clan, Ref<JagString> name) {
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

void Chat::add(Ref<JagString> name, int type, Ref<JagString> message) {
    add(-1, type, message, nullptr, name);
}

void Chat::addClanChannelMessage(Ref<JagString> message, Ref<JagString> name, Ref<JagString> clan) {
    add(-1, 9, message, clan, name);
}

// static initializers, in Java's textual order
void Chat::clinit() {
    types = JArray<int>(100);
    clans = JArray<Ref<JagString>>(100);
    messages = JArray<Ref<JagString>>(100);
    phraseIds = JArray<int>(100);
    names = JArray<Ref<JagString>>(100);
    recentMessages = JArray<int64_t>(100);
}

} // namespace rt4
