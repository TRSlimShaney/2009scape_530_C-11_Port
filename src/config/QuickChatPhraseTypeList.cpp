#include "config/QuickChatPhraseTypeList.h"

#include "config/ConfigList.inl"
#include "config/QuickChatPhraseType.h"

namespace rt4 {

template class ConfigList<QuickChatPhraseTypeList, QuickChatPhraseType>;

int QuickChatPhraseTypeList::archive1PhraseCount = 0;
int QuickChatPhraseTypeList::archive2PhraseCount = 0;
Ref<Js5> QuickChatPhraseTypeList::archive2;

void QuickChatPhraseTypeList::init(const Ref<Js5>& js5Archive2, const Ref<Js5>& js5Archive1) {
    archive = js5Archive1;
    archive2 = js5Archive2;
    archive1PhraseCount = archive->getGroupCapacity(GROUP);
    archive2PhraseCount = archive2->getGroupCapacity(GROUP);
}

Array<int8_t> QuickChatPhraseTypeList::fetch(int id) {
    return id < 32768 ? archive->fetchFile(GROUP, id) : archive2->fetchFile(GROUP, id & 0x7FFF);
}

void QuickChatPhraseTypeList::toArchiveOf(int id, const Array<int>& numbers) {
    if (id < 32768 || numbers == nullptr) return;
    for (int& number : numbers) number |= 0x8000;
}

} // namespace rt4
