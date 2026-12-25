#include "rt4/ObjTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/LocalizedText.h"
#include "rt4/ObjType.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareFont.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> ObjTypeList::types;
Ref<SoftLruHashTable> ObjTypeList::models;
Ref<SoftLruHashTable> ObjTypeList::objectSpriteCache;
bool ObjTypeList::allowMembers;
Ref<Js5> ObjTypeList::modelsArchive;
Ref<SoftwareFont> ObjTypeList::font;
JArray<Ref<JagString>> ObjTypeList::defaultOps;
JArray<Ref<JagString>> ObjTypeList::defaultIops;
int ObjTypeList::capacity;
Ref<Js5> ObjTypeList::archive;

ObjTypeList::ObjTypeList() {
}

ObjTypeList::~ObjTypeList() {
}

void ObjTypeList::init(Ref<Js5> objArchive, Ref<SoftwareFont> softwareFont, Ref<Js5> modelsJs5) {
    allowMembers = true;
    modelsArchive = modelsJs5;
    archive = objArchive;
    int lastGroup = archive->capacity() - 1;
    capacity = archive->getGroupCapacity(lastGroup) + lastGroup * 256;
    defaultIops = JArray<Ref<JagString>>{nullptr, nullptr, nullptr, nullptr, LocalizedText::DROP};
    defaultOps = JArray<Ref<JagString>>{nullptr, nullptr, LocalizedText::TAKE, nullptr, nullptr};
    font = softwareFont;
}

Ref<ObjType> ObjTypeList::get(int id) {
    Ref<ObjType> obj = jcast<ObjType>(types->get((int64_t)id));
    if (obj != nullptr) {
        return obj;
    }
    JArray<int8_t> data = archive->fetchFile(getGroupId(id), getFileId(id));
    obj = jnew<ObjType>();
    obj->id = id;
    if (data != nullptr) {
        obj->decode(jnew<Buffer>(data));
    }
    obj->postDecode();
    if (obj->certtemplate != -1) {
        [&]() { Ref<ObjType> seq1 = ObjTypeList::get(obj->certlink); obj->generateCertificate(seq1, ObjTypeList::get(obj->certtemplate)); }();
    }
    if (obj->lentTemplate != -1) {
        [&]() { Ref<ObjType> seq2 = ObjTypeList::get(obj->lentLink); obj->generateLent(seq2, ObjTypeList::get(obj->lentTemplate)); }();
    }
    if (!allowMembers && obj->members) {
        obj->name = LocalizedText::MEMBERS_OBJECT;
        obj->team = 0;
        obj->iops = defaultIops;
        obj->stockMarket = false;
        obj->ops = defaultOps;
    }
    types->put(obj, (int64_t)id);
    return obj;
}

void ObjTypeList::removeSoft() {
    types->removeSoft();
    models->removeSoft();
    objectSpriteCache->removeSoft();
}

void ObjTypeList::clear() {
    types->clear();
    models->clear();
    objectSpriteCache->clear();
}

void ObjTypeList::clean() {
    types->clean(5);
    models->clean(5);
    objectSpriteCache->clean(5);
}

void ObjTypeList::setAllowMembers(bool allow) {
    if (allow != allowMembers) {
        allowMembers = allow;
        clear();
    }
}

void ObjTypeList::clearModels() {
    models->clear();
}

void ObjTypeList::clearSprites() {
    objectSpriteCache->clear();
}

int ObjTypeList::getFileId(int id) {
    return id & 0xFF;
}

int ObjTypeList::getGroupId(int id) {
    return jvm::iushr(id, 8);
}

// static initializers, in Java's textual order
void ObjTypeList::clinit() {
    types = jnew<SoftLruHashTable>(64);
    models = jnew<SoftLruHashTable>(50);
    objectSpriteCache = jnew<SoftLruHashTable>(100);
}

} // namespace rt4
