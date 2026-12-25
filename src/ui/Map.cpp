#include "ui/Map.h"

#include "core/Buffer.h"
#include "core/Text.h"
#include "core/LinkedList.h"
#include "core/Node.h"
#include "core/SecondaryNode.h"
#include "world/MapChunk.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Map::Map(Text group, Text name, int originX, int originY, int backgroundColor, bool valid, int defaultZoom) {
    this->originY = originY;
    this->backgroundColor = backgroundColor;
    this->valid = valid;
    this->group = group;
    this->name = name;
    this->defaultZoom = defaultZoom;
    this->originX = originX;
    if (this->defaultZoom == 255) {
        this->defaultZoom = 0;
    }
    chunks = makeRef<LinkedList<MapChunk>>();
}

Map::~Map() = default;

Ref<Map> Map::create(Ref<Buffer> buffer) {
    Text group = buffer->gjstr();
    Text name = buffer->gjstr();
    int originX = buffer->g2();
    int originY = buffer->g2();
    int backgroundColor = buffer->g4();
    bool valid = buffer->g1() == 1;
    int defaultZoom = buffer->g1();
    Ref<Map> map = makeRef<Map>(group, name, originX, originY, backgroundColor, valid, defaultZoom);
    int len = buffer->g1();
    for (int i = 0; i < len; i++) {
        int minX = buffer->g2();
        int maxX = buffer->g2();
        int maxZ = buffer->g2();
        int minZ = buffer->g2();
        map->chunks->addTail(makeRef<MapChunk>(minX, maxX, maxZ, minZ));
    }
    map->computeBounds();
    return map;
}

bool Map::containsDisplayCoordinate(int displayY, int displayX) {
    if ((displayMinX > displayX) || (displayX > displayMaxZ) || (displayY < displayMaxX) || (displayY > displayMinZ)) {
        return false;
    }
    for (Ref<MapChunk> chunk = chunks->head(); chunk != nullptr; chunk = chunks->next()) {
        if (chunk->containsDisplay(displayY, displayX)) {
            return true;
        }
    }
    return false;
}

void Map::computeBounds() {
    displayMaxX = 12800;
    displayMaxZ = 0;
    displayMinZ = 0;
    displayMinX = 12800;
    for (Ref<MapChunk> chunk = chunks->head(); chunk != nullptr; chunk = chunks->next()) {
        if (chunk->displayMaxX < displayMaxX) {
            displayMaxX = chunk->displayMaxX;
        }
        if (chunk->displayMinX < displayMinX) {
            displayMinX = chunk->displayMinX;
        }
        if (chunk->displayMaxZ > displayMaxZ) {
            displayMaxZ = chunk->displayMaxZ;
        }
        if (displayMinZ < chunk->displayMinZ) {
            displayMinZ = chunk->displayMinZ;
        }
    }
}

} // namespace rt4
