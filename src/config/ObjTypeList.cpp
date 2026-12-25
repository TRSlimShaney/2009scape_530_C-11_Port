#include "config/ObjTypeList.h"

#include "cache/Js5.h"
#include "config/ObjType.h"
#include "core/Buffer.h"
#include "core/JagString.h"
#include "core/LocalizedText.h"
#include "graphics/Model.h"
#include "graphics/SoftwareFont.h"
#include "graphics/Sprite.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ObjectCache<Ref<ObjType>> ObjTypeList::types(64);
ObjectCache<Ref<Model>> ObjTypeList::models(50);
ObjectCache<Ref<Sprite>> ObjTypeList::objectSpriteCache(100);
bool ObjTypeList::allowMembers;
Ref<Js5> ObjTypeList::modelsArchive;
Ref<SoftwareFont> ObjTypeList::font;
JArray<Ref<JagString>> ObjTypeList::defaultOps;
JArray<Ref<JagString>> ObjTypeList::defaultIops;
int ObjTypeList::capacity;
Ref<Js5> ObjTypeList::archive;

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
    Ref<ObjType> obj = types.get((int64_t)id);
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
    types.put(obj, (int64_t)id);
    return obj;
}

void ObjTypeList::removeOld() {
    types.removeOld();
    models.removeOld();
    objectSpriteCache.removeOld();
}

void ObjTypeList::clear() {
    types.clear();
    models.clear();
    objectSpriteCache.clear();
}

void ObjTypeList::clean() {
    types.clean(5);
    models.clean(5);
    objectSpriteCache.clean(5);
}

void ObjTypeList::setAllowMembers(bool allow) {
    if (allow != allowMembers) {
        allowMembers = allow;
        clear();
    }
}

void ObjTypeList::clearModels() {
    models.clear();
}

void ObjTypeList::clearSprites() {
    objectSpriteCache.clear();
}

int ObjTypeList::getFileId(int id) {
    return id & 0xFF;
}

int ObjTypeList::getGroupId(int id) {
    return jvm::iushr(id, 8);
}

} // namespace rt4
