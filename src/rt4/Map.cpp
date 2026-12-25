#include "rt4/Map.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/LinkedList.h"
#include "rt4/MapChunk.h"
#include "rt4/Node.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Map::Map(jvm::Ref<JagString> group, jvm::Ref<JagString> name, int originX, int originY, int backgroundColor, bool valid, int defaultZoom) {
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
    chunks = jvm::jnew<LinkedList>();
}

Map::~Map() {
}

jvm::Ref<Map> Map::create(jvm::Ref<Buffer> buffer) {
    jvm::Ref<Map> map = [&]() -> jvm::Ref<Map> { jvm::Ref<JagString> seq1 = buffer->gjstr(); jvm::Ref<JagString> seq2 = buffer->gjstr(); int seq3 = buffer->g2(); int seq4 = buffer->g2(); int seq5 = buffer->g4(); bool seq6 = buffer->g1() == 1; return jvm::jnew<Map>(seq1, seq2, seq3, seq4, seq5, seq6, buffer->g1()); }();
    int len = buffer->g1();
    for (int i = 0; i < len; i++) {
        map->chunks->addTail([&]() -> jvm::Ref<MapChunk> { int seq7 = buffer->g2(); int seq8 = buffer->g2(); int seq9 = buffer->g2(); return jvm::jnew<MapChunk>(seq7, seq8, seq9, buffer->g2()); }());
    }
    map->computeBounds();
    return map;
}

bool Map::containsDisplayCoordinate(int displayY, int displayX) {
    if ((displayMinX > displayX) || (displayX > displayMaxZ) || (displayY < displayMaxX) || (displayY > displayMinZ)) {
        return false;
    }
    for (jvm::Ref<MapChunk> chunk = jvm::jcast<MapChunk>(chunks->head()); chunk != nullptr; chunk = jvm::jcast<MapChunk>(chunks->next())) {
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
    for (jvm::Ref<MapChunk> chunk = jvm::jcast<MapChunk>(chunks->head()); chunk != nullptr; chunk = jvm::jcast<MapChunk>(chunks->next())) {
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
