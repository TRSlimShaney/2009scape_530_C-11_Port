#include "rt4/VertexNormal.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

VertexNormal::VertexNormal() {
}

VertexNormal::VertexNormal(jvm::Ref<VertexNormal> other) {
    magnitude = other->magnitude;
    x = other->x;
    y = other->y;
    z = other->z;
}

VertexNormal::~VertexNormal() {
}

} // namespace rt4
