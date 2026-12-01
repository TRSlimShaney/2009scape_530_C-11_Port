// rt4/QuickChatCatTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- QuickChatCatTypeList --------------------------------------------------

jvm::Ref<LruHashTable> QuickChatCatTypeList::types;
jvm::Ref<Js5> QuickChatCatTypeList::archive1;
jvm::Ref<Js5> QuickChatCatTypeList::archive2;

QuickChatCatTypeList::QuickChatCatTypeList() {
}

QuickChatCatTypeList::~QuickChatCatTypeList() {
}

// client!ja.a (Lclient!ve;Lclient!ve;I)V
void QuickChatCatTypeList::init(jvm::Ref<Js5> quickChatArchive2, jvm::Ref<Js5> quickChatArchive1) {
    QuickChatCatTypeList::archive1 = quickChatArchive1;
    QuickChatCatTypeList::archive2 = quickChatArchive2;
}

// client!tb.b (IB)Lclient!bc;
jvm::Ref<QuickChatCatType> QuickChatCatTypeList::get(jint id) {
    jvm::Ref<QuickChatCatType> quickChatCat = jvm::jcast<QuickChatCatType>(QuickChatCatTypeList::types->get((jlong)id));
    if (quickChatCat != nullptr) {
        return quickChatCat;
    }
    jvm::JArray<jbyte> data;
    if (id < 32768) {
        data = QuickChatCatTypeList::archive1->fetchFile(0, id);
    } else {
        data = QuickChatCatTypeList::archive2->fetchFile(0, id & 0x7FFF);
    }
    quickChatCat = jvm::jnew<QuickChatCatType>();
    if (data != nullptr) {
        quickChatCat->decode(jvm::jnew<Buffer>(data));
    }
    if (id >= 32768) {
        quickChatCat->postDecode();
    }
    QuickChatCatTypeList::types->put(quickChatCat, (jlong)id);
    return quickChatCat;
}

// static initializers, in Java's textual order
void QuickChatCatTypeList::clinit() {
    types = jvm::jnew<LruHashTable>(64);
}


} // namespace rt4
