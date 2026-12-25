#include "config/SpotAnimTypeList.h"

#include "cache/Js5.h"
#include "config/SpotAnimType.h"
#include "core/Buffer.h"
#include "core/SoftLruHashTable.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> SpotAnimTypeList::types;
Ref<SoftLruHashTable> SpotAnimTypeList::models;
Ref<Js5> SpotAnimTypeList::modelsArchive;
Ref<Js5> SpotAnimTypeList::archive;

void SpotAnimTypeList::init(Ref<Js5> modelsJs5, Ref<Js5> spotAnimJs5) {
    modelsArchive = modelsJs5;
    archive = spotAnimJs5;
}

Ref<SpotAnimType> SpotAnimTypeList::get(int id) {
    Ref<SpotAnimType> spotAnim = jcast<SpotAnimType>(types->get((int64_t)id));
    if (spotAnim != nullptr) {
        return spotAnim;
    }
    JArray<int8_t> src = archive->fetchFile(getArchiveId(id), getFileId(id));
    spotAnim = jnew<SpotAnimType>();
    spotAnim->id = id;
    if (src != nullptr) {
        spotAnim->decode(jnew<Buffer>(src));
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

void SpotAnimTypeList::clinit() {
    types = jnew<SoftLruHashTable>(64);
    models = jnew<SoftLruHashTable>(30);
}

} // namespace rt4
