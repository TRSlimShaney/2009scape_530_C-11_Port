#include "config/QuickChatCatTypeList.h"

#include <cstdint>

#include "config/ConfigList.inl"
#include "config/QuickChatCatType.h"
#include "core/Array.h"

namespace rt4 {

template class ConfigList<QuickChatCatTypeList, QuickChatCatType>;

Ref<Js5> QuickChatCatTypeList::archive2;

void QuickChatCatTypeList::init(const Ref<Js5>& quickChatArchive2, const Ref<Js5>& quickChatArchive1) {
    archive = quickChatArchive1;
    archive2 = quickChatArchive2;
}

Array<int8_t> QuickChatCatTypeList::fetch(int id) {
    return id < 32768 ? archive->fetchFile(GROUP, id) : archive2->fetchFile(GROUP, id & 0x7FFF);
}

} // namespace rt4
