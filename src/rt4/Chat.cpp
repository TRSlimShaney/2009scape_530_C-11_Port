// rt4/Chat.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Chat.h"

#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Chat ------------------------------------------------------------------

jvm::JArray<jint> Chat::types;
jvm::JArray<jvm::Ref<JagString> > Chat::clans;
jvm::JArray<jvm::Ref<JagString> > Chat::messages;
jvm::JArray<jint> Chat::phraseIds;
jvm::JArray<jvm::Ref<JagString> > Chat::names;
jvm::JArray<jlong> Chat::recentMessages;
jint Chat::transmitAt = 0;
jint Chat::size = 0;
jint Chat::tradeFilter = 0;
jint Chat::privateFilter = 0;
jint Chat::publicFilter = 0;
jint Chat::messageCounter = 0;

Chat::Chat() {
}

Chat::~Chat() {
}

// client!md.a (IILclient!na;Lclient!na;BLclient!na;)V
void Chat::add(jint phraseId, jint type, jvm::Ref<JagString> message, jvm::Ref<JagString> clan, jvm::Ref<JagString> name) {
    for (jint i = 99; i > 0; i--) {
        Chat::types[i] = Chat::types[i - 1];
        Chat::names[i] = Chat::names[i - 1];
        Chat::messages[i] = Chat::messages[i - 1];
        Chat::clans[i] = Chat::clans[i - 1];
        Chat::phraseIds[i] = Chat::phraseIds[i - 1];
    }
    Chat::size++;
    Chat::types[0] = type;
    Chat::names[0] = name;
    Chat::transmitAt = InterfaceList::transmitTimer;
    Chat::phraseIds[0] = phraseId;
    Chat::messages[0] = message;
    Chat::clans[0] = clan;
}

// client!i.a (Lclient!na;ILclient!na;I)V
void Chat::add(jvm::Ref<JagString> name, jint type, jvm::Ref<JagString> message) {
    Chat::add(-1, type, message, nullptr, name);
}

// client!fm.a (ILclient!na;Lclient!na;Lclient!na;I)V
void Chat::addClanChannelMessage(jvm::Ref<JagString> message, jvm::Ref<JagString> name, jvm::Ref<JagString> clan) {
    Chat::add(-1, 9, message, clan, name);
}

// static initializers, in Java's textual order
void Chat::clinit() {
    types = jvm::JArray<jint>(100);
    clans = jvm::JArray<jvm::Ref<JagString> >(100);
    messages = jvm::JArray<jvm::Ref<JagString> >(100);
    phraseIds = jvm::JArray<jint>(100);
    names = jvm::JArray<jvm::Ref<JagString> >(100);
    recentMessages = jvm::JArray<jlong>(100);
}


} // namespace rt4
