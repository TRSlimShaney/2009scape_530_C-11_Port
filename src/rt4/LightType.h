#ifndef RT4_LIGHTTYPE_H
#define RT4_LIGHTTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;

class LightType : public jvm::JObject {
public:
    int alphaMin = 2048;
    int flickerType = 0;
    int alphaMax = 0;
    int flickerSpeed = 2048;

    LightType();
    virtual ~LightType();

    void decode(jvm::Ref<Buffer> buf, int id);
    void decode(int opcode, jvm::Ref<Buffer> buf, int id);
};

} // namespace rt4

#endif
