// rt4/MsiTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MsiTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/MsiType.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MsiTypeList -----------------------------------------------------------

jvm::Ref<SoftLruHashTable> MsiTypeList::types;
jvm::Ref<SoftLruHashTable> MsiTypeList::sprites;
jvm::Ref<Js5> MsiTypeList::archive;
jvm::Ref<Js5> MsiTypeList::spritesArchive;
jint MsiTypeList::blueDelta;
jint MsiTypeList::greenDelta;
jint MsiTypeList::redDelta;

MsiTypeList::MsiTypeList() {
}

MsiTypeList::~MsiTypeList() {
}

// client!da.c (II)Lclient!aa;
jvm::Ref<MsiType> MsiTypeList::get(jint id) {
    jvm::Ref<MsiType> type = jvm::jcast<MsiType>(MsiTypeList::types->get((jlong)id));
    if (type != nullptr) {
        return type;
    }
    jvm::JArray<jbyte> data = MsiTypeList::archive->fetchFile(34, id);
    type = jvm::jnew<MsiType>();
    if (data != nullptr) {
        type->decode(jvm::jnew<Buffer>(data), id);
    }
    MsiTypeList::types->put(type, (jlong)id);
    return type;
}

// client!og.a (Lclient!ve;Lclient!ve;B)V
void MsiTypeList::init(jvm::Ref<Js5> js5, jvm::Ref<Js5> spriteJs5) {
    MsiTypeList::spritesArchive = spriteJs5;
    jint randA = jvm::d2i((jvm::mathRandom() * 21.0)) - 10;
    MsiTypeList::archive = js5;
    jint randB = jvm::d2i((jvm::mathRandom() * 21.0)) - 10;
    MsiTypeList::archive->getGroupCapacity(34);
    jint randC = jvm::d2i((jvm::mathRandom() * 21.0)) - 10;
    jint randBase = jvm::d2i((jvm::mathRandom() * 41.0)) - 20;
    MsiTypeList::blueDelta = randBase + randB;
    MsiTypeList::greenDelta = randA + randBase;
    MsiTypeList::redDelta = randBase + randC;
}

// client!qg.h (I)V
void MsiTypeList::clear() {
    MsiTypeList::types->clear();
    MsiTypeList::sprites->clear();
}

// client!vl.b (I)V
void MsiTypeList::removeSoft() {
    MsiTypeList::types->removeSoft();
    MsiTypeList::sprites->removeSoft();
}

// client!wh.a (II)V
void MsiTypeList::clean() {
    MsiTypeList::types->clean(5);
    MsiTypeList::sprites->clean(5);
}

// static initializers, in Java's textual order
void MsiTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
    sprites = jvm::jnew<SoftLruHashTable>(64);
}


} // namespace rt4
