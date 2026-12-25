#ifndef RT4_LIGHTTYPE_H
#define RT4_LIGHTTYPE_H

#include "jvm/jvm.h"
#include "config/ConfigType.h"

namespace rt4 {

class Buffer;

class LightType : public ConfigType {
public:
    int alphaMin = 2048;
    int flickerType = 0;
    int alphaMax = 0;
    int flickerSpeed = 2048;

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
