#ifndef RT4_VERTEXNORMAL_H
#define RT4_VERTEXNORMAL_H

#include "jvm/jvm.h"

namespace rt4 {

class VertexNormal : public jvm::JObject {
public:
    int y{};
    int magnitude{};
    int z{};
    int x{};

    VertexNormal() = default;
    explicit VertexNormal(Ref<VertexNormal> other);
};

} // namespace rt4

#endif
