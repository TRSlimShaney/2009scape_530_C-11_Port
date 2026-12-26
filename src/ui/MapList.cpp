#include "ui/MapList.h"

#include "cache/Js5.h"
#include "core/Buffer.h"
#include "core/Text.h"
#include "core/LinkedList.h"
#include "core/Node.h"
#include "graphics/SoftwareSprite.h"
#include "ui/Map.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<LinkedList<Map>> MapList::maps = makeRef<LinkedList<Map>>();
Ref<Js5> MapList::archive;
Array<Ref<SoftwareSprite>> MapList::sprites;
Array<bool> MapList::visibility;

void MapList::init(Array<Ref<SoftwareSprite>> mapSprites, Ref<Js5> js5) {
    archive = js5;
    sprites = mapSprites;
    visibility = Array<bool>(sprites.length());
    maps->clear();
    int groupId = archive->getGroupId("details");
    Array<int> fileIds = archive->getFileIds(groupId);
    for (int i = 0; i < fileIds.length(); i++) {
        maps->addTail(Map::create(makeRef<Buffer>(archive->fetchFile(groupId, fileIds[i]))));
    }
}

Ref<Map> MapList::get(Text name) {
    for (Ref<Map> map = maps->head(); map != nullptr; map = maps->next()) {
        if (map->group == name) {
            return map;
        }
    }
    return nullptr;
}

Ref<Map> MapList::getContainingSource(int displayX, int displayY) {
    for (Ref<Map> map = maps->head(); map != nullptr; map = maps->next()) {
        if (map->valid && map->containsDisplayCoordinate(displayY, displayX)) {
            return map;
        }
    }
    return nullptr;
}

bool MapList::shows(const Text& group, int displayX, int displayY) {
    for (Ref<Map> map = maps->head(); map != nullptr; map = maps->next()) {
        if (map->valid && map->containsDisplayCoordinate(displayY, displayX) && map->group.equalsIgnoreCase(group)) return true;
    }
    return false;
}

bool MapList::isMapVisible(int index) {
    return index >= 0 && MapList::visibility.length() > index && MapList::visibility[index];
}

void MapList::toggleMapVisibility(int index) {
    if (index >= 0 && MapList::visibility.length() > index) {
        visibility[index] = !visibility[index];
    }
}

} // namespace rt4
