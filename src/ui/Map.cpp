#include "ui/Map.h"

#include "core/Buffer.h"
#include "core/JagString.h"
#include "core/LinkedList.h"
#include "core/Node.h"
#include "core/SecondaryNode.h"
#include "world/MapChunk.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Map::Map(Ref<JagString> group, Ref<JagString> name, int originX, int originY, int backgroundColor, bool valid, int defaultZoom) {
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
    chunks = jnew<LinkedList>();
}

Map::~Map() = default;

Ref<Map> Map::create(Ref<Buffer> buffer) {
    Ref<Map> map = [&]() -> Ref<Map> { Ref<JagString> seq1 = buffer->gjstr(); Ref<JagString> seq2 = buffer->gjstr(); int seq3 = buffer->g2(); int seq4 = buffer->g2(); int seq5 = buffer->g4(); bool seq6 = buffer->g1() == 1; return jnew<Map>(seq1, seq2, seq3, seq4, seq5, seq6, buffer->g1()); }();
    int len = buffer->g1();
    for (int i = 0; i < len; i++) {
        map->chunks->addTail([&]() -> Ref<MapChunk> { int seq7 = buffer->g2(); int seq8 = buffer->g2(); int seq9 = buffer->g2(); return jnew<MapChunk>(seq7, seq8, seq9, buffer->g2()); }());
    }
    map->computeBounds();
    return map;
}

bool Map::containsDisplayCoordinate(int displayY, int displayX) {
    if ((displayMinX > displayX) || (displayX > displayMaxZ) || (displayY < displayMaxX) || (displayY > displayMinZ)) {
        return false;
    }
    for (Ref<MapChunk> chunk = jcast<MapChunk>(chunks->head()); chunk != nullptr; chunk = jcast<MapChunk>(chunks->next())) {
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
    for (Ref<MapChunk> chunk = jcast<MapChunk>(chunks->head()); chunk != nullptr; chunk = jcast<MapChunk>(chunks->next())) {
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
