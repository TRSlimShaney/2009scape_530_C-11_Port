#ifndef RT4_CHAT_H
#define RT4_CHAT_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class Chat : public jvm::JObject {
public:
    static JArray<int> types;
    static JArray<Ref<JagString>> clans;
    static JArray<Ref<JagString>> messages;
    static JArray<int> phraseIds;
    static JArray<Ref<JagString>> names;
    static JArray<int64_t> recentMessages;
    static int transmitAt;
    static int size;
    static int tradeFilter;
    static int privateFilter;
    static int publicFilter;
    static int messageCounter;

    Chat();
    virtual ~Chat();

    static void add(int phraseId, int type, Ref<JagString> message, Ref<JagString> clan, Ref<JagString> name);
    static void add(Ref<JagString> name, int type, Ref<JagString> message);
    static void addClanChannelMessage(Ref<JagString> message, Ref<JagString> name, Ref<JagString> clan);

    static void clinit();
};

} // namespace rt4

#endif
