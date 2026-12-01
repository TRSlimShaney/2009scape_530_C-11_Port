// rt4/LocTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/LocTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/LocType.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- LocTypeList -----------------------------------------------------------

jvm::Ref<SoftLruHashTable> LocTypeList::types;
jvm::Ref<SoftLruHashTable> LocTypeList::rawModelCache;
jvm::Ref<SoftLruHashTable> LocTypeList::staticEntityCache;
jvm::Ref<SoftLruHashTable> LocTypeList::animatedEntityCache;
jboolean LocTypeList::allowMembers;
jvm::Ref<Js5> LocTypeList::locsArchive;
jvm::Ref<Js5> LocTypeList::modelsArchive;

LocTypeList::LocTypeList() {
}

LocTypeList::~LocTypeList() {
}

// client!wc.a (II)Lclient!pb;
jvm::Ref<LocType> LocTypeList::get(jint id) {
    jvm::Ref<LocType> loc = jvm::jcast<LocType>(LocTypeList::types->get((jlong)id));
    if (loc != nullptr) {
        return loc;
    }
    jvm::JArray<jbyte> data = LocTypeList::locsArchive->fetchFile(LocTypeList::getGroupId(id), LocTypeList::getFileId(id));
    loc = jvm::jnew<LocType>();
    loc->id = id;
    if (data != nullptr) {
        loc->decode(jvm::jnew<Buffer>(data));
    }
    loc->postDecode();
    if (!LocTypeList::allowMembers && loc->members) {
        loc->ops = nullptr;
    }
    if (loc->breakroutefinding) {
        loc->blockwalk = 0;
        loc->blockrange = false;
    }
    LocTypeList::types->put(loc, (jlong)id);
    return loc;
}

// client!ui.c (II)I
jint LocTypeList::getGroupId(jint id) {
    return jvm::iushr(id, 8);
}

// client!cj.a (IB)I
jint LocTypeList::getFileId(jint id) {
    return id & 0xFF;
}

// client!oi.a (ILclient!ve;Lclient!ve;Z)V
void LocTypeList::init(jvm::Ref<Js5> locsJs5, jvm::Ref<Js5> modelsJs5) {
    LocTypeList::allowMembers = true;
    LocTypeList::modelsArchive = modelsJs5;
    LocTypeList::locsArchive = locsJs5;
}

// client!oe.b (I)V
void LocTypeList::removeSoft() {
    LocTypeList::types->removeSoft();
    LocTypeList::rawModelCache->removeSoft();
    LocTypeList::staticEntityCache->removeSoft();
    LocTypeList::animatedEntityCache->removeSoft();
}

// client!va.b (II)V
void LocTypeList::clean() {
    LocTypeList::types->clean(5);
    LocTypeList::rawModelCache->clean(5);
    LocTypeList::staticEntityCache->clean(5);
    LocTypeList::animatedEntityCache->clean(5);
}

// client!hb.c (I)V
void LocTypeList::clear() {
    LocTypeList::types->clear();
    LocTypeList::rawModelCache->clear();
    LocTypeList::staticEntityCache->clear();
    LocTypeList::animatedEntityCache->clear();
}

// client!pe.a (BZ)V
void LocTypeList::setAllowMembers(jboolean allow) {
    if (allow != LocTypeList::allowMembers) {
        LocTypeList::allowMembers = allow;
        LocTypeList::clear();
    }
}

// static initializers, in Java's textual order
void LocTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
    rawModelCache = jvm::jnew<SoftLruHashTable>(500);
    staticEntityCache = jvm::jnew<SoftLruHashTable>(30);
    animatedEntityCache = jvm::jnew<SoftLruHashTable>(50);
}


} // namespace rt4
