#ifndef RT4_CHAT_H
#define RT4_CHAT_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class Chat : public jvm::JObject {
public:
    static jvm::JArray<int> types;
    static jvm::JArray<jvm::Ref<JagString> > clans;
    static jvm::JArray<jvm::Ref<JagString> > messages;
    static jvm::JArray<int> phraseIds;
    static jvm::JArray<jvm::Ref<JagString> > names;
    static jvm::JArray<int64_t> recentMessages;
    static int transmitAt;
    static int size;
    static int tradeFilter;
    static int privateFilter;
    static int publicFilter;
    static int messageCounter;

    Chat();
    virtual ~Chat();

    static void add(int phraseId, int type, jvm::Ref<JagString> message, jvm::Ref<JagString> clan, jvm::Ref<JagString> name);
    static void add(jvm::Ref<JagString> name, int type, jvm::Ref<JagString> message);
    static void addClanChannelMessage(jvm::Ref<JagString> message, jvm::Ref<JagString> name, jvm::Ref<JagString> clan);

    static void clinit();
};

} // namespace rt4

#endif
