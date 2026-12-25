#include "graphics/VertexNormal.h"

#include "jvm/JavaExternals.h"

namespace rt4 {

VertexNormal::VertexNormal(Ref<VertexNormal> other) {
    magnitude = other->magnitude;
    x = other->x;
    y = other->y;
    z = other->z;
}

} // namespace rt4
