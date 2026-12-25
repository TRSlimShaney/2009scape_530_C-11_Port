#ifndef RT4_ENVIRONMENT_H
#define RT4_ENVIRONMENT_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;

class Environment : public jvm::JObject {
public:
    int screenColorRgb{};
    float light1Diffuse{};
    int lightZ{};
    float lightModelAmbient{};
    int fogColorRgb{};
    int lightY{};
    float light0Diffuse{};
    int fogDepth{};
    int lightX{};

    Environment();
    explicit Environment(jvm::Ref<Buffer> buffer);
    virtual ~Environment();

};

} // namespace rt4

#endif
