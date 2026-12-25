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

jvm::Ref<SoftLruHashTable> MsiTypeList::types;
jvm::Ref<SoftLruHashTable> MsiTypeList::sprites;
jvm::Ref<Js5> MsiTypeList::archive;
jvm::Ref<Js5> MsiTypeList::spritesArchive;
int MsiTypeList::blueDelta;
int MsiTypeList::greenDelta;
int MsiTypeList::redDelta;

MsiTypeList::MsiTypeList() {
}

MsiTypeList::~MsiTypeList() {
}

jvm::Ref<MsiType> MsiTypeList::get(int id) {
    jvm::Ref<MsiType> type = jvm::jcast<MsiType>(types->get((int64_t)id));
    if (type != nullptr) {
        return type;
    }
    jvm::JArray<int8_t> data = archive->fetchFile(34, id);
    type = jvm::jnew<MsiType>();
    if (data != nullptr) {
        type->decode(jvm::jnew<Buffer>(data), id);
    }
    types->put(type, (int64_t)id);
    return type;
}

void MsiTypeList::init(jvm::Ref<Js5> js5, jvm::Ref<Js5> spriteJs5) {
    spritesArchive = spriteJs5;
    int randA = jvm::d2i((jvm::mathRandom() * 21.0)) - 10;
    archive = js5;
    int randB = jvm::d2i((jvm::mathRandom() * 21.0)) - 10;
    archive->getGroupCapacity(34);
    int randC = jvm::d2i((jvm::mathRandom() * 21.0)) - 10;
    int randBase = jvm::d2i((jvm::mathRandom() * 41.0)) - 20;
    blueDelta = randBase + randB;
    greenDelta = randA + randBase;
    redDelta = randBase + randC;
}

void MsiTypeList::clear() {
    types->clear();
    sprites->clear();
}

void MsiTypeList::removeSoft() {
    types->removeSoft();
    sprites->removeSoft();
}

void MsiTypeList::clean() {
    types->clean(5);
    sprites->clean(5);
}

// static initializers, in Java's textual order
void MsiTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
    sprites = jvm::jnew<SoftLruHashTable>(64);
}

} // namespace rt4
