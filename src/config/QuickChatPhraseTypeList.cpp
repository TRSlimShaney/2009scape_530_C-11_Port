#include "config/QuickChatPhraseTypeList.h"

#include "cache/Js5.h"
#include "config/QuickChatCommandDecoder.h"
#include "config/QuickChatPhraseType.h"
#include "core/Buffer.h"
#include "core/JagString.h"
#include "core/LruHashTable.h"
#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<LruHashTable<QuickChatPhraseType>> QuickChatPhraseTypeList::types;
Ref<Js5> QuickChatPhraseTypeList::archive2;
Ref<QuickChatCommandDecoder> QuickChatPhraseTypeList::decoder;
Ref<Js5> QuickChatPhraseTypeList::archive1;
int QuickChatPhraseTypeList::archive1PhraseCount = 0;
int QuickChatPhraseTypeList::archive2PhraseCount = 0;

void QuickChatPhraseTypeList::init(Ref<Js5> js5Archive2, Ref<Js5> js5Archive1, Ref<QuickChatCommandDecoder> commandDecoder) {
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

Ref<QuickChatPhraseType> QuickChatPhraseTypeList::get(int id) {
    Ref<QuickChatPhraseType> quickChatPhrase = types->get((int64_t)id);
    if (quickChatPhrase != nullptr) {
        return quickChatPhrase;
    }
    JArray<int8_t> data;
    if (id < 32768) {
        data = archive1->fetchFile(1, id);
    } else {
        data = archive2->fetchFile(1, id & 0x7FFF);
    }
    quickChatPhrase = jnew<QuickChatPhraseType>();
    if (data != nullptr) {
        quickChatPhrase->decode(jnew<Buffer>(data));
    }
    if (id >= 32768) {
        quickChatPhrase->postDecode();
    }
    types->put(quickChatPhrase, (int64_t)id);
    return quickChatPhrase;
}

Ref<JagString> QuickChatPhraseTypeList::formatDynamicValue(JArray<int> params, int64_t value, int commandType) {
    if (decoder != nullptr) {
        Ref<JagString> decoded = decoder->decode(commandType, params, value);
        if (decoded != nullptr) {
            return decoded;
        }
    }
    return JagString::parseLong(value);
}

void QuickChatPhraseTypeList::clinit() {
    types = jnew<LruHashTable<QuickChatPhraseType>>(64);
}

} // namespace rt4
