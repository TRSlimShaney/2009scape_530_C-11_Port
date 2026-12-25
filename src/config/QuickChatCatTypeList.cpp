#include "config/QuickChatCatTypeList.h"

#include "cache/Js5.h"
#include "config/QuickChatCatType.h"
#include "core/Buffer.h"
#include "core/LruHashTable.h"
#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<LruHashTable<QuickChatCatType>> QuickChatCatTypeList::types;
Ref<Js5> QuickChatCatTypeList::archive1;
Ref<Js5> QuickChatCatTypeList::archive2;

void QuickChatCatTypeList::init(Ref<Js5> quickChatArchive2, Ref<Js5> quickChatArchive1) {
    archive1 = quickChatArchive1;
    archive2 = quickChatArchive2;
}

Ref<QuickChatCatType> QuickChatCatTypeList::get(int id) {
    Ref<QuickChatCatType> quickChatCat = types->get((int64_t)id);
    if (quickChatCat != nullptr) {
        return quickChatCat;
    }
    JArray<int8_t> data;
    if (id < 32768) {
        data = archive1->fetchFile(0, id);
    } else {
        data = archive2->fetchFile(0, id & 0x7FFF);
    }
    quickChatCat = jnew<QuickChatCatType>();
    if (data != nullptr) {
        quickChatCat->decode(jnew<Buffer>(data));
    }
    if (id >= 32768) {
        quickChatCat->postDecode();
    }
    types->put(quickChatCat, (int64_t)id);
    return quickChatCat;
}

void QuickChatCatTypeList::clinit() {
    types = jnew<LruHashTable<QuickChatCatType>>(64);
}

} // namespace rt4
