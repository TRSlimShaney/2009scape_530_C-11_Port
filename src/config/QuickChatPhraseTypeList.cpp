#include "config/QuickChatPhraseTypeList.h"

#include <cstdint>

#include "config/ConfigList.inl"
#include "config/QuickChatCommandDecoder.h"
#include "config/QuickChatPhraseType.h"
#include "core/Array.h"

namespace rt4 {

template class ConfigList<QuickChatPhraseTypeList, QuickChatPhraseType>;

int QuickChatPhraseTypeList::archive1PhraseCount = 0;
int QuickChatPhraseTypeList::archive2PhraseCount = 0;
Ref<Js5> QuickChatPhraseTypeList::archive2;
Ref<QuickChatCommandDecoder> QuickChatPhraseTypeList::decoder;

void QuickChatPhraseTypeList::init(Ref<Js5> js5Archive2, Ref<Js5> js5Archive1, Ref<QuickChatCommandDecoder> commandDecoder) {
    archive = js5Archive1;
    archive2 = js5Archive2;
    decoder = commandDecoder;
    if (archive != nullptr) archive1PhraseCount = archive->getGroupCapacity(GROUP);
    if (archive2 != nullptr) archive2PhraseCount = archive2->getGroupCapacity(GROUP);
}

Array<int8_t> QuickChatPhraseTypeList::fetch(int id) {
    return id < 32768 ? archive->fetchFile(GROUP, id) : archive2->fetchFile(GROUP, id & 0x7FFF);
}

Text QuickChatPhraseTypeList::formatDynamicValue(Array<int> params, int64_t value, int commandType) {
    if (decoder != nullptr) {
        Text decoded = decoder->decode(commandType, params, value);
        if (decoded != nullptr) {
            return decoded;
        }
    }
    return Text::number(value);
}

} // namespace rt4
