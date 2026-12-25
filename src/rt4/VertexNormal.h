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

    VertexNormal();
    explicit VertexNormal(jvm::Ref<VertexNormal> other);
    virtual ~VertexNormal();

};

} // namespace rt4

#endif
