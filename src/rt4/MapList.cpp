#include "rt4/MapList.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/LinkedList.h"
#include "rt4/Map.h"
#include "rt4/Node.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<LinkedList> MapList::maps;
jvm::Ref<JagString> MapList::DETAILS_GROUP;
jvm::Ref<Js5> MapList::archive;
jvm::JArray<jvm::Ref<SoftwareSprite> > MapList::sprites;
jvm::JArray<bool> MapList::visibility;

MapList::MapList() {
}

MapList::~MapList() {
}

void MapList::init(jvm::JArray<jvm::Ref<SoftwareSprite> > mapSprites, jvm::Ref<Js5> js5) {
    archive = js5;
    sprites = mapSprites;
    visibility = jvm::JArray<bool>(sprites.length());
    maps->clear();
    int groupId = archive->getGroupId(DETAILS_GROUP);
    jvm::JArray<int> fileIds = archive->getFileIds(groupId);
    for (int i = 0; i < fileIds.length(); i++) {
        maps->addTail(Map::create(jvm::jnew<Buffer>(archive->fetchFile(groupId, fileIds[i]))));
    }
}

jvm::Ref<Map> MapList::get(jvm::Ref<JagString> name) {
    for (jvm::Ref<Map> map = jvm::jcast<Map>(maps->head()); map != nullptr; map = jvm::jcast<Map>(maps->next())) {
        if (map->group->strEquals(name)) {
            return map;
        }
    }
    return nullptr;
}

jvm::Ref<Map> MapList::getContainingSource(int displayX, int displayY) {
    for (jvm::Ref<Map> map = jvm::jcast<Map>(maps->head()); map != nullptr; map = jvm::jcast<Map>(maps->next())) {
        if (map->valid && map->containsDisplayCoordinate(displayY, displayX)) {
            return map;
        }
    }
    return nullptr;
}

bool MapList::isMapVisible(int index) {
    return index >= 0 && MapList::visibility.length() > index && MapList::visibility[index];
}

void MapList::toggleMapVisibility(int index) {
    if (index >= 0 && MapList::visibility.length() > index) {
        visibility[index] = !visibility[index];
    }
}

// static initializers, in Java's textual order
void MapList::clinit() {
    maps = jvm::jnew<LinkedList>();
    DETAILS_GROUP = JagString::parse(jvm::String("details"));
}

} // namespace rt4
