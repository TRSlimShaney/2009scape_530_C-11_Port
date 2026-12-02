// rt4/Map.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Map -------------------------------------------------------------------

// client!bn.<init> (Lclient!na;Lclient!na;IIIZI)V
Map::Map(jvm::Ref<JagString> group, jvm::Ref<JagString> name, jint originX, jint originY, jint backgroundColor, jboolean valid, jint defaultZoom) {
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
    this->chunks = jvm::jnew<LinkedList>();
}

Map::~Map() {
}

// client!rb.a (Lclient!wa;Z)Lclient!bn;
jvm::Ref<Map> Map::create(jvm::Ref<Buffer> buffer) {
    jvm::Ref<Map> map = [&]() -> jvm::Ref<Map> { jvm::Ref<JagString> seq1 = buffer->gjstr(); jvm::Ref<JagString> seq2 = buffer->gjstr(); jint seq3 = buffer->g2(); jint seq4 = buffer->g2(); jint seq5 = buffer->g4(); jboolean seq6 = buffer->g1() == 1; return jvm::jnew<Map>(seq1, seq2, seq3, seq4, seq5, seq6, buffer->g1()); }();
    jint len = buffer->g1();
    for (jint i = 0; i < len; i++) {
        map->chunks->addTail([&]() -> jvm::Ref<MapChunk> { jint seq7 = buffer->g2(); jint seq8 = buffer->g2(); jint seq9 = buffer->g2(); return jvm::jnew<MapChunk>(seq7, seq8, seq9, buffer->g2()); }());
    }
    map->computeBounds();
    return map;
}

// client!bn.a (IBI)Z
jboolean Map::containsDisplayCoordinate(jint displayY, jint displayX) {
    if ((this->displayMinX > displayX) || (displayX > this->displayMaxZ) || (displayY < this->displayMaxX) || (displayY > this->displayMinZ)) {
        return false;
    }
    for (jvm::Ref<MapChunk> chunk = jvm::jcast<MapChunk>(this->chunks->head()); chunk != nullptr; chunk = jvm::jcast<MapChunk>(this->chunks->next())) {
        if (chunk->containsDisplay(displayY, displayX)) {
            return true;
        }
    }
    return false;
}

// client!bn.f (B)V
void Map::computeBounds() {
    this->displayMaxX = 12800;
    this->displayMaxZ = 0;
    this->displayMinZ = 0;
    this->displayMinX = 12800;
    for (jvm::Ref<MapChunk> chunk = jvm::jcast<MapChunk>(this->chunks->head()); chunk != nullptr; chunk = jvm::jcast<MapChunk>(this->chunks->next())) {
        if (chunk->displayMaxX < this->displayMaxX) {
            this->displayMaxX = chunk->displayMaxX;
        }
        if (chunk->displayMinX < this->displayMinX) {
            this->displayMinX = chunk->displayMinX;
        }
        if (chunk->displayMaxZ > this->displayMaxZ) {
            this->displayMaxZ = chunk->displayMaxZ;
        }
        if (this->displayMinZ < chunk->displayMinZ) {
            this->displayMinZ = chunk->displayMinZ;
        }
    }
}


} // namespace rt4
