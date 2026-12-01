// rt4/QuickChatPhraseTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/QuickChatPhraseTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/LruHashTable.h"
#include "rt4/QuickChatCommandDecoder.h"
#include "rt4/QuickChatPhraseType.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- QuickChatPhraseTypeList -----------------------------------------------

jvm::Ref<LruHashTable> QuickChatPhraseTypeList::types;
jvm::Ref<Js5> QuickChatPhraseTypeList::archive2;
jvm::Ref<QuickChatCommandDecoder> QuickChatPhraseTypeList::decoder;
jvm::Ref<Js5> QuickChatPhraseTypeList::archive1;
jint QuickChatPhraseTypeList::archive1PhraseCount = 0;
jint QuickChatPhraseTypeList::archive2PhraseCount = 0;

QuickChatPhraseTypeList::QuickChatPhraseTypeList() {
}

QuickChatPhraseTypeList::~QuickChatPhraseTypeList() {
}

// client!ej.a (Lclient!ve;ILclient!ve;Lclient!of;)V
void QuickChatPhraseTypeList::init(jvm::Ref<Js5> js5Archive2, jvm::Ref<Js5> js5Archive1, jvm::Ref<QuickChatCommandDecoder> commandDecoder) {
    QuickChatPhraseTypeList::archive2 = js5Archive2;
    QuickChatPhraseTypeList::decoder = commandDecoder;
    QuickChatPhraseTypeList::archive1 = js5Archive1;
    if (QuickChatPhraseTypeList::archive1 != nullptr) {
        QuickChatPhraseTypeList::archive1PhraseCount = QuickChatPhraseTypeList::archive1->getGroupCapacity(1);
    }
    if (QuickChatPhraseTypeList::archive2 != nullptr) {
        QuickChatPhraseTypeList::archive2PhraseCount = QuickChatPhraseTypeList::archive2->getGroupCapacity(1);
    }
}

// client!sj.b (II)Lclient!cb;
jvm::Ref<QuickChatPhraseType> QuickChatPhraseTypeList::get(jint id) {
    jvm::Ref<QuickChatPhraseType> quickChatPhrase = jvm::jcast<QuickChatPhraseType>(QuickChatPhraseTypeList::types->get((jlong)id));
    if (quickChatPhrase != nullptr) {
        return quickChatPhrase;
    }
    jvm::JArray<jbyte> data;
    if (id < 32768) {
        data = QuickChatPhraseTypeList::archive1->fetchFile(1, id);
    } else {
        data = QuickChatPhraseTypeList::archive2->fetchFile(1, id & 0x7FFF);
    }
    quickChatPhrase = jvm::jnew<QuickChatPhraseType>();
    if (data != nullptr) {
        quickChatPhrase->decode(jvm::jnew<Buffer>(data));
    }
    if (id >= 32768) {
        quickChatPhrase->postDecode();
    }
    QuickChatPhraseTypeList::types->put(quickChatPhrase, (jlong)id);
    return quickChatPhrase;
}

// client!ha.a ([IJIZ)Lclient!na;
jvm::Ref<JagString> QuickChatPhraseTypeList::formatDynamicValue(jvm::JArray<jint> params, jlong value, jint commandType) {
    if (QuickChatPhraseTypeList::decoder != nullptr) {
        jvm::Ref<JagString> decoded = QuickChatPhraseTypeList::decoder->decode(commandType, params, value);
        if (decoded != nullptr) {
            return decoded;
        }
    }
    return JagString::parseLong(value);
}

// static initializers, in Java's textual order
void QuickChatPhraseTypeList::clinit() {
    types = jvm::jnew<LruHashTable>(64);
}


} // namespace rt4
