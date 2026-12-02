// rt4/MapChunk.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MapChunk.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MapChunk --------------------------------------------------------------

// client!lh.<init> (IIII)V
MapChunk::MapChunk(jint minX, jint maxX, jint maxZ, jint minZ) {
    this->displayMinZ = minZ;
    this->displayMaxX = maxX;
    this->displayMaxZ = maxZ;
    this->displayMinX = minX;
}

MapChunk::~MapChunk() {
}

// client!lh.a (BII)Z
jboolean MapChunk::containsDisplay(jint x, jint z) {
    return z >= this->displayMinX && this->displayMaxZ >= z && this->displayMaxX <= x && x <= this->displayMinZ;
}


} // namespace rt4
