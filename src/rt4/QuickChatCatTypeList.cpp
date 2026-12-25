#include "rt4/QuickChatCatTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/LruHashTable.h"
#include "rt4/QuickChatCatType.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<LruHashTable> QuickChatCatTypeList::types;
jvm::Ref<Js5> QuickChatCatTypeList::archive1;
jvm::Ref<Js5> QuickChatCatTypeList::archive2;

QuickChatCatTypeList::QuickChatCatTypeList() {
}

QuickChatCatTypeList::~QuickChatCatTypeList() {
}

void QuickChatCatTypeList::init(jvm::Ref<Js5> quickChatArchive2, jvm::Ref<Js5> quickChatArchive1) {
    archive1 = quickChatArchive1;
    archive2 = quickChatArchive2;
}

jvm::Ref<QuickChatCatType> QuickChatCatTypeList::get(int id) {
    jvm::Ref<QuickChatCatType> quickChatCat = jvm::jcast<QuickChatCatType>(types->get((int64_t)id));
    if (quickChatCat != nullptr) {
        return quickChatCat;
    }
    jvm::JArray<int8_t> data;
    if (id < 32768) {
        data = archive1->fetchFile(0, id);
    } else {
        data = archive2->fetchFile(0, id & 0x7FFF);
    }
    quickChatCat = jvm::jnew<QuickChatCatType>();
    if (data != nullptr) {
        quickChatCat->decode(jvm::jnew<Buffer>(data));
    }
    if (id >= 32768) {
        quickChatCat->postDecode();
    }
    types->put(quickChatCat, (int64_t)id);
    return quickChatCat;
}

// static initializers, in Java's textual order
void QuickChatCatTypeList::clinit() {
    types = jvm::jnew<LruHashTable>(64);
}

} // namespace rt4
