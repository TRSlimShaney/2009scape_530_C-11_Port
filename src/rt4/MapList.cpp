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

Ref<LinkedList> MapList::maps;
Ref<JagString> MapList::DETAILS_GROUP;
Ref<Js5> MapList::archive;
JArray<Ref<SoftwareSprite>> MapList::sprites;
JArray<bool> MapList::visibility;

MapList::MapList() {
}

MapList::~MapList() {
}

void MapList::init(JArray<Ref<SoftwareSprite>> mapSprites, Ref<Js5> js5) {
    archive = js5;
    sprites = mapSprites;
    visibility = JArray<bool>(sprites.length());
    maps->clear();
    int groupId = archive->getGroupId(DETAILS_GROUP);
    JArray<int> fileIds = archive->getFileIds(groupId);
    for (int i = 0; i < fileIds.length(); i++) {
        maps->addTail(Map::create(jnew<Buffer>(archive->fetchFile(groupId, fileIds[i]))));
    }
}

Ref<Map> MapList::get(Ref<JagString> name) {
    for (Ref<Map> map = jcast<Map>(maps->head()); map != nullptr; map = jcast<Map>(maps->next())) {
        if (map->group->strEquals(name)) {
            return map;
        }
    }
    return nullptr;
}

Ref<Map> MapList::getContainingSource(int displayX, int displayY) {
    for (Ref<Map> map = jcast<Map>(maps->head()); map != nullptr; map = jcast<Map>(maps->next())) {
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
    maps = jnew<LinkedList>();
    DETAILS_GROUP = JagString::parse(jvm::String("details"));
}

} // namespace rt4
