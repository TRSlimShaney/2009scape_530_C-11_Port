#include "config/ObjTypeList.h"

#include "config/ConfigList.inl"
#include "config/ObjType.h"
#include "core/Errors.h"
#include "core/UniqueArray.h"
#include "core/LocalizedText.h"
#include "graphics/Model.h"
#include "graphics/SoftwareFont.h"
#include "graphics/Sprite.h"

namespace rt4 {

template class ConfigList<ObjTypeList, ObjType>;

ObjectCache<Ref<Model>> ObjTypeList::models(50);
ObjectCache<Ref<Sprite>> ObjTypeList::objectSpriteCache(100);
Borrowed<Js5> ObjTypeList::modelsArchive;
Ref<SoftwareFont> ObjTypeList::font;
int ObjTypeList::capacity;
bool ObjTypeList::allowMembers;
UniqueArray<Text> ObjTypeList::defaultOps;
UniqueArray<Text> ObjTypeList::defaultIops;

void ObjTypeList::init(Js5& objArchive, const Ref<SoftwareFont>& softwareFont, Js5& modelsJs5) {
    allowMembers = true;
    modelsArchive = modelsJs5;
    archive = objArchive;
    font = softwareFont;
    const int lastGroup = archive->capacity() - 1;
    capacity = archive->getGroupCapacity(lastGroup) + (lastGroup << FILE_BITS);
    defaultIops = UniqueArray<Text>{nullptr, nullptr, nullptr, nullptr, LocalizedText::of(Phrase::DROP)};
    defaultOps = UniqueArray<Text>{nullptr, nullptr, LocalizedText::of(Phrase::TAKE), nullptr, nullptr};
}

Ref<ObjType> ObjTypeList::create(int id) {
    // Items made of other ones are made of plain ones.
    static int depth = 0;
    struct Nested {
        Nested() { depth++; }
        ~Nested() { depth--; }
    } nested;
    if (depth > 8) throw Error("Items made of each other");
    Ref<ObjType> obj = ConfigList::create(id);
    if (obj->certtemplate != -1) obj->makeCertificate(*get(obj->certlink), *get(obj->certtemplate));
    if (obj->lentTemplate != -1) obj->makeLent(*get(obj->lentLink), *get(obj->lentTemplate));
    if (!allowMembers && obj->members) {
        obj->name = LocalizedText::of(Phrase::MEMBERS_OBJECT);
        obj->team = 0;
        obj->iops = defaultIops.clone();
        obj->stockMarket = false;
        obj->ops = defaultOps.clone();
    }
    return obj;
}

void ObjTypeList::setAllowMembers(bool allow) {
    if (allow != allowMembers) {
        allowMembers = allow;
        clear();
    }
}

void ObjTypeList::clear() {
    ConfigList::clear();
    models.clear();
    objectSpriteCache.clear();
}

void ObjTypeList::clean() {
    ConfigList::clean();
    models.clean(MAX_AGE);
    objectSpriteCache.clean(MAX_AGE);
}

void ObjTypeList::removeOld() {
    ConfigList::removeOld();
    models.removeOld();
    objectSpriteCache.removeOld();
}

} // namespace rt4
