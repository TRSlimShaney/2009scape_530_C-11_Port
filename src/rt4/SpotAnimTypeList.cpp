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

jvm::Ref<SoftLruHashTable> SpotAnimTypeList::types;
jvm::Ref<SoftLruHashTable> SpotAnimTypeList::models;
jvm::Ref<Js5> SpotAnimTypeList::modelsArchive;
jvm::Ref<Js5> SpotAnimTypeList::archive;

SpotAnimTypeList::SpotAnimTypeList() {
}

SpotAnimTypeList::~SpotAnimTypeList() {
}

void SpotAnimTypeList::init(jvm::Ref<Js5> modelsJs5, jvm::Ref<Js5> spotAnimJs5) {
    modelsArchive = modelsJs5;
    archive = spotAnimJs5;
}

jvm::Ref<SpotAnimType> SpotAnimTypeList::get(int id) {
    jvm::Ref<SpotAnimType> spotAnim = jvm::jcast<SpotAnimType>(types->get((int64_t)id));
    if (spotAnim != nullptr) {
        return spotAnim;
    }
    jvm::JArray<int8_t> src = archive->fetchFile(getArchiveId(id), getFileId(id));
    spotAnim = jvm::jnew<SpotAnimType>();
    spotAnim->id = id;
    if (src != nullptr) {
        spotAnim->decode(jvm::jnew<Buffer>(src));
    }
    types->put(spotAnim, (int64_t)id);
    return spotAnim;
}

int SpotAnimTypeList::getArchiveId(int id) {
    return jvm::iushr(id, 8);
}

int SpotAnimTypeList::getFileId(int id) {
    return id & 0xFF;
}

void SpotAnimTypeList::clean() {
    types->clean(5);
    models->clean(5);
}

void SpotAnimTypeList::clear() {
    types->clear();
    models->clear();
}

void SpotAnimTypeList::removeSoft() {
    types->removeSoft();
    models->removeSoft();
}

// static initializers, in Java's textual order
void SpotAnimTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
    models = jvm::jnew<SoftLruHashTable>(30);
}

} // namespace rt4
