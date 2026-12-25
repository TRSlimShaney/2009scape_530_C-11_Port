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

jvm::Ref<LruHashTable> QuickChatPhraseTypeList::types;
jvm::Ref<Js5> QuickChatPhraseTypeList::archive2;
jvm::Ref<QuickChatCommandDecoder> QuickChatPhraseTypeList::decoder;
jvm::Ref<Js5> QuickChatPhraseTypeList::archive1;
int QuickChatPhraseTypeList::archive1PhraseCount = 0;
int QuickChatPhraseTypeList::archive2PhraseCount = 0;

QuickChatPhraseTypeList::QuickChatPhraseTypeList() {
}

QuickChatPhraseTypeList::~QuickChatPhraseTypeList() {
}

void QuickChatPhraseTypeList::init(jvm::Ref<Js5> js5Archive2, jvm::Ref<Js5> js5Archive1, jvm::Ref<QuickChatCommandDecoder> commandDecoder) {
    archive2 = js5Archive2;
    decoder = commandDecoder;
    archive1 = js5Archive1;
    if (archive1 != nullptr) {
        archive1PhraseCount = archive1->getGroupCapacity(1);
    }
    if (archive2 != nullptr) {
        archive2PhraseCount = archive2->getGroupCapacity(1);
    }
}

jvm::Ref<QuickChatPhraseType> QuickChatPhraseTypeList::get(int id) {
    jvm::Ref<QuickChatPhraseType> quickChatPhrase = jvm::jcast<QuickChatPhraseType>(types->get((int64_t)id));
    if (quickChatPhrase != nullptr) {
        return quickChatPhrase;
    }
    jvm::JArray<int8_t> data;
    if (id < 32768) {
        data = archive1->fetchFile(1, id);
    } else {
        data = archive2->fetchFile(1, id & 0x7FFF);
    }
    quickChatPhrase = jvm::jnew<QuickChatPhraseType>();
    if (data != nullptr) {
        quickChatPhrase->decode(jvm::jnew<Buffer>(data));
    }
    if (id >= 32768) {
        quickChatPhrase->postDecode();
    }
    types->put(quickChatPhrase, (int64_t)id);
    return quickChatPhrase;
}

jvm::Ref<JagString> QuickChatPhraseTypeList::formatDynamicValue(jvm::JArray<int> params, int64_t value, int commandType) {
    if (decoder != nullptr) {
        jvm::Ref<JagString> decoded = decoder->decode(commandType, params, value);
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
