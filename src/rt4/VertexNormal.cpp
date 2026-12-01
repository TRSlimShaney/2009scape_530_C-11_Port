// rt4/VertexNormal.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/VertexNormal.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- VertexNormal ----------------------------------------------------------

// client!hd.<init> ()V
VertexNormal::VertexNormal() {
}

// client!hd.<init> (Lclient!hd;)V
VertexNormal::VertexNormal(jvm::Ref<VertexNormal> other) {
    this->magnitude = other->magnitude;
    this->x = other->x;
    this->y = other->y;
    this->z = other->z;
}

VertexNormal::~VertexNormal() {
}


} // namespace rt4
