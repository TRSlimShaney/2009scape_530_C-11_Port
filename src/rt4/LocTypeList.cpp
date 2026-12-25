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

jvm::Ref<SoftLruHashTable> LocTypeList::types;
jvm::Ref<SoftLruHashTable> LocTypeList::rawModelCache;
jvm::Ref<SoftLruHashTable> LocTypeList::staticEntityCache;
jvm::Ref<SoftLruHashTable> LocTypeList::animatedEntityCache;
bool LocTypeList::allowMembers;
jvm::Ref<Js5> LocTypeList::locsArchive;
jvm::Ref<Js5> LocTypeList::modelsArchive;

LocTypeList::LocTypeList() {
}

LocTypeList::~LocTypeList() {
}

jvm::Ref<LocType> LocTypeList::get(int id) {
    jvm::Ref<LocType> loc = jvm::jcast<LocType>(types->get((int64_t)id));
    if (loc != nullptr) {
        return loc;
    }
    jvm::JArray<int8_t> data = locsArchive->fetchFile(getGroupId(id), getFileId(id));
    loc = jvm::jnew<LocType>();
    loc->id = id;
    if (data != nullptr) {
        loc->decode(jvm::jnew<Buffer>(data));
    }
    loc->postDecode();
    if (!allowMembers && loc->members) {
        loc->ops = nullptr;
    }
    if (loc->breakroutefinding) {
        loc->blockwalk = 0;
        loc->blockrange = false;
    }
    types->put(loc, (int64_t)id);
    return loc;
}

int LocTypeList::getGroupId(int id) {
    return jvm::iushr(id, 8);
}

int LocTypeList::getFileId(int id) {
    return id & 0xFF;
}

void LocTypeList::init(jvm::Ref<Js5> locsJs5, jvm::Ref<Js5> modelsJs5) {
    allowMembers = true;
    modelsArchive = modelsJs5;
    locsArchive = locsJs5;
}

void LocTypeList::removeSoft() {
    types->removeSoft();
    rawModelCache->removeSoft();
    staticEntityCache->removeSoft();
    animatedEntityCache->removeSoft();
}

void LocTypeList::clean() {
    types->clean(5);
    rawModelCache->clean(5);
    staticEntityCache->clean(5);
    animatedEntityCache->clean(5);
}

void LocTypeList::clear() {
    types->clear();
    rawModelCache->clear();
    staticEntityCache->clear();
    animatedEntityCache->clear();
}

void LocTypeList::setAllowMembers(bool allow) {
    if (allow != allowMembers) {
        allowMembers = allow;
        clear();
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
