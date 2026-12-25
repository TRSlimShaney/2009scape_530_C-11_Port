#include "rt4/VertexNormal.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

VertexNormal::VertexNormal() {
}

VertexNormal::VertexNormal(Ref<VertexNormal> other) {
    magnitude = other->magnitude;
    x = other->x;
    y = other->y;
    z = other->z;
}

VertexNormal::~VertexNormal() {
}

} // namespace rt4
