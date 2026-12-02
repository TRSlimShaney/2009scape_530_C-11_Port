// rt4/MapList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- MapList ---------------------------------------------------------------

jvm::Ref<LinkedList> MapList::maps;
jvm::Ref<JagString> MapList::DETAILS_GROUP;
jvm::Ref<Js5> MapList::archive;
jvm::JArray<jvm::Ref<SoftwareSprite> > MapList::sprites;
jvm::JArray<jboolean> MapList::visibility;

MapList::MapList() {
}

MapList::~MapList() {
}

// client!ta.a ([Lclient!mm;ILclient!ve;)V
void MapList::init(jvm::JArray<jvm::Ref<SoftwareSprite> > mapSprites, jvm::Ref<Js5> js5) {
    MapList::archive = js5;
    MapList::sprites = mapSprites;
    MapList::visibility = jvm::JArray<jboolean>(MapList::sprites.length());
    MapList::maps->clear();
    jint groupId = MapList::archive->getGroupId(MapList::DETAILS_GROUP);
    jvm::JArray<jint> fileIds = MapList::archive->getFileIds(groupId);
    for (jint i = 0; i < fileIds.length(); i++) {
        MapList::maps->addTail(Map::create(jvm::jnew<Buffer>(MapList::archive->fetchFile(groupId, fileIds[i]))));
    }
}

// client!jk.a (ILclient!na;)Lclient!bn;
jvm::Ref<Map> MapList::get(jvm::Ref<JagString> name) {
    for (jvm::Ref<Map> map = jvm::jcast<Map>(MapList::maps->head()); map != nullptr; map = jvm::jcast<Map>(MapList::maps->next())) {
        if (map->group->strEquals(name)) {
            return map;
        }
    }
    return nullptr;
}

// client!ce.a (IBI)Lclient!bn;
jvm::Ref<Map> MapList::getContainingSource(jint displayX, jint displayY) {
    for (jvm::Ref<Map> map = jvm::jcast<Map>(MapList::maps->head()); map != nullptr; map = jvm::jcast<Map>(MapList::maps->next())) {
        if (map->valid && map->containsDisplayCoordinate(displayY, displayX)) {
            return map;
        }
    }
    return nullptr;
}

// client!hb.b (II)Z
jboolean MapList::isMapVisible(jint index) {
    return index >= 0 && MapList::visibility.length() > index && MapList::visibility[index];
}

// client!ui.d (II)V
void MapList::toggleMapVisibility(jint index) {
    if (index >= 0 && MapList::visibility.length() > index) {
        MapList::visibility[index] = !MapList::visibility[index];
    }
}

// static initializers, in Java's textual order
void MapList::clinit() {
    maps = jvm::jnew<LinkedList>();
    DETAILS_GROUP = JagString::parse(jvm::String("details"));
}


} // namespace rt4
