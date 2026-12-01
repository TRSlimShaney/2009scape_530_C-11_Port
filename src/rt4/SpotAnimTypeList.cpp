// rt4/SpotAnimTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SpotAnimTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SpotAnimType.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SpotAnimTypeList ------------------------------------------------------

jvm::Ref<SoftLruHashTable> SpotAnimTypeList::types;
jvm::Ref<SoftLruHashTable> SpotAnimTypeList::models;
jvm::Ref<Js5> SpotAnimTypeList::modelsArchive;
jvm::Ref<Js5> SpotAnimTypeList::archive;

SpotAnimTypeList::SpotAnimTypeList() {
}

SpotAnimTypeList::~SpotAnimTypeList() {
}

// client!vk.a (Lclient!ve;Lclient!ve;I)V
void SpotAnimTypeList::init(jvm::Ref<Js5> modelsJs5, jvm::Ref<Js5> spotAnimJs5) {
    SpotAnimTypeList::modelsArchive = modelsJs5;
    SpotAnimTypeList::archive = spotAnimJs5;
}

// client!ck.a (BI)Lclient!eg;
jvm::Ref<SpotAnimType> SpotAnimTypeList::get(jint id) {
    jvm::Ref<SpotAnimType> spotAnim = jvm::jcast<SpotAnimType>(SpotAnimTypeList::types->get((jlong)id));
    if (spotAnim != nullptr) {
        return spotAnim;
    }
    jvm::JArray<jbyte> src = SpotAnimTypeList::archive->fetchFile(SpotAnimTypeList::getArchiveId(id), SpotAnimTypeList::getFileId(id));
    spotAnim = jvm::jnew<SpotAnimType>();
    spotAnim->id = id;
    if (src != nullptr) {
        spotAnim->decode(jvm::jnew<Buffer>(src));
    }
    SpotAnimTypeList::types->put(spotAnim, (jlong)id);
    return spotAnim;
}

// client!qk.a (ZI)I
jint SpotAnimTypeList::getArchiveId(jint id) {
    return jvm::iushr(id, 8);
}

// client!kf.a (II)I
jint SpotAnimTypeList::getFileId(jint id) {
    return id & 0xFF;
}

// client!kl.c (II)V
void SpotAnimTypeList::clean() {
    SpotAnimTypeList::types->clean(5);
    SpotAnimTypeList::models->clean(5);
}

// client!ub.a (Z)V
void SpotAnimTypeList::clear() {
    SpotAnimTypeList::types->clear();
    SpotAnimTypeList::models->clear();
}

// client!fk.a (B)V
void SpotAnimTypeList::removeSoft() {
    SpotAnimTypeList::types->removeSoft();
    SpotAnimTypeList::models->removeSoft();
}

// static initializers, in Java's textual order
void SpotAnimTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
    models = jvm::jnew<SoftLruHashTable>(30);
}


} // namespace rt4
